#pragma once
#include "ota_archive_issuer.hpp"
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
namespace thm::qualification {
// Host-only append-only-by-interface file store. Private pre-existing
// directory required. Not a tamper-resistant archive or history authority.
// A partially written entry is preserved and blocks reissuance for its key.
class HostOtaArchive final {
    int dir_{-1};
    using Name=std::array<char,69>;
    struct Lock {
        int fd;bool held;
        explicit Lock(int f) noexcept:fd(f),held(f>=0&&flock(f,LOCK_EX|LOCK_NB)==0){}
        ~Lock(){if(held)(void)flock(fd,LOCK_UN);}
    };
    static std::optional<Name> name(OtaArchiveMessage const& m) noexcept {
        candidate::ImageDigest hash{};
        if(sodium_init()<0||crypto_hash_sha256(hash.data(),m.data(),m.size())!=0)return {};
        Name out{};constexpr char hex[]="0123456789abcdef";
        std::size_t i=0;
        for(auto b:hash){out[i++]=hex[b>>4];out[i++]=hex[b&15];}
        out[i++]='.';out[i++]='o';out[i++]='t';out[i++]='a';
        // Name includes terminator after 68 characters.
        return out;
    }
    bool private_directory() const noexcept {
        struct stat st{};
        return dir_>=0&&fstat(dir_,&st)==0&&S_ISDIR(st.st_mode)&&
               st.st_uid==geteuid()&&(st.st_mode&0077)==0;
    }
    static bool private_regular(int fd) noexcept {
        struct stat st{};
        return fstat(fd,&st)==0&&S_ISREG(st.st_mode)&&st.st_uid==geteuid()&&
               (st.st_mode&0077)==0&&st.st_nlink==1&&
               st.st_size==static_cast<off_t>(OtaArchiveMessage{}.size());
    }
    static bool transfer(int fd,std::uint8_t* data,std::size_t count,bool writing) noexcept {
        std::size_t pos=0;
        while(pos<count){
            const auto n=writing ? ::write(fd,data+pos,count-pos) : ::read(fd,data+pos,count-pos);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)return false;
            pos+=static_cast<std::size_t>(n);
        }
        return true;
    }
    std::optional<OtaArchiveMessage> read_locked(Name const& n,bool sync) noexcept {
        const int fd=openat(dir_,n.data(),O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
        if(fd<0)return {};
        OtaArchiveMessage bytes{};
        bool ok=private_regular(fd)&&transfer(fd,bytes.data(),bytes.size(),false)&&
                (!sync||fsync(fd)==0)&&private_regular(fd);
        if(close(fd)!=0)ok=false;
        return ok?std::optional{bytes}:std::nullopt;
    }
public:
    explicit HostOtaArchive(int directory_fd) noexcept {
        if(directory_fd<0)return;
        dir_=openat(directory_fd,".",O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
        struct stat st{};
        if(dir_>=0&&(fstat(dir_,&st)!=0||!S_ISDIR(st.st_mode)||st.st_uid!=geteuid()||(st.st_mode&0077)!=0)){
            (void)close(dir_);dir_=-1;
        }
    }
    ~HostOtaArchive(){if(dir_>=0)(void)close(dir_);}
    HostOtaArchive(HostOtaArchive const&)=delete;
    HostOtaArchive& operator=(HostOtaArchive const&)=delete;
    [[nodiscard]] std::optional<OtaArchiveMessage> read(OtaArchiveMessage const& m) noexcept {
        Lock lock(dir_);const auto n=name(m);
        if(!lock.held||!n||!private_directory())return {};
        const auto bytes=read_locked(*n,false);
        return bytes==m&&private_directory()?bytes:std::nullopt;
    }
    [[nodiscard]] ManifestCommit persist(OtaArchiveMessage const& m) noexcept {
        using R=ManifestCommit;
        Lock lock(dir_);const auto n=name(m);
        if(!lock.held||!n||!private_directory())return R::refused;
        const int fd=openat(dir_,n->data(),O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600);
        if(fd<0){
            if(errno!=EEXIST)return R::refused;
            // Existing exact record is idempotent only after durability
            // is established again. Never overwrite a collision or partial.
            if(read_locked(*n,true)!=m)return R::refused;
            return fsync(dir_)==0&&private_directory()?R::committed:R::unknown;
        }
        auto bytes=m;
        bool ok=transfer(fd,bytes.data(),bytes.size(),true)&&fsync(fd)==0;
        if(close(fd)!=0)ok=false;
        if(!ok||fsync(dir_)!=0||read_locked(*n,false)!=m||!private_directory())return R::unknown;
        return R::committed;
    }
};
// Independent history and signing ports are deliberately distinct. No
// default authorization, no local private key and no device-side signer.
struct HostOtaHistoryPort {
    void* context{};
    bool (*authorize)(void*,OtaArchiveMessage const&,candidate::Tick) noexcept{};
};
struct HostOtaSignerPort {
    void* context{};
    std::optional<candidate::ImageSignature> (*sign)(void*,OtaArchiveMessage const&) noexcept{};
};
class HostOtaArchiveIssuer final {
    HostOtaArchive archive_;
    const HostOtaHistoryPort history_;
    const HostOtaSignerPort signer_;
    OtaArchiveIssuer issuer_;
public:
    HostOtaArchiveIssuer(int directory_fd,std::uint64_t domain,std::array<std::uint8_t,32> key,
        HostOtaHistoryPort history,HostOtaSignerPort signer) noexcept:
        archive_(directory_fd),history_(history),signer_(signer),issuer_(domain,key,{this,
            [](void* p,OtaArchiveMessage const& m,candidate::Tick tick) noexcept{
                auto const& h=static_cast<HostOtaArchiveIssuer*>(p)->history_;
                return h.context&&h.authorize&&h.authorize(h.context,m,tick);
            },[](void* p,OtaArchiveMessage const& m) noexcept{
                return static_cast<HostOtaArchiveIssuer*>(p)->archive_.persist(m);
            },[](void* p,OtaArchiveMessage const& m) noexcept{
                return static_cast<HostOtaArchiveIssuer*>(p)->archive_.read(m);
            },[](void* p,OtaArchiveMessage const& m) noexcept -> std::optional<candidate::ImageSignature>{
                auto const& s=static_cast<HostOtaArchiveIssuer*>(p)->signer_;
                if(!s.context||!s.sign)return {};
                return s.sign(s.context,m);
            },[](void*) noexcept{return platform_monotonic_tick();}}){}
    HostOtaArchiveIssuer(HostOtaArchiveIssuer const&)=delete;
    HostOtaArchiveIssuer& operator=(HostOtaArchiveIssuer const&)=delete;
    [[nodiscard]] OtaArchiveIssueResult issue(OtaSelectionJournalBytes const& raw,
        candidate::BootIdentity const& current,candidate::BootIdentity const& rejected,
        bool predecessor,candidate::Tick duration,bool approval) noexcept {
        if(!history_.context||!history_.authorize||!signer_.context||!signer_.sign)return {};
        return issuer_.issue(raw,current,rejected,predecessor,duration,approval);
    }
};
}
