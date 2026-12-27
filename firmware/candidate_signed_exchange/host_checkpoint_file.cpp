#include "host_checkpoint_file.hpp"
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <limits>
namespace thm::qualification {
namespace {
constexpr char name[]="checkpoint.bin",temp[]="checkpoint.pending";
struct Lock{
    int fd;bool locked;
    explicit Lock(int f) noexcept:fd(f),locked(f>=0&&flock(f,LOCK_EX|LOCK_NB)==0){}
    ~Lock(){if(locked)(void)flock(fd,LOCK_UN);}
};
bool private_regular(int fd) noexcept {
    struct stat st{};
    return fstat(fd,&st)==0&&S_ISREG(st.st_mode)&&st.st_uid==geteuid()&&
           (st.st_mode&0077)==0&&st.st_nlink==1&&st.st_size==static_cast<off_t>(CheckpointBytes{}.size());
}
}
HostCheckpointFile::HostCheckpointFile(int directory_fd) noexcept {
    if(directory_fd<0)return;
    dir_=openat(directory_fd,".",O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
    struct stat st{};
    if(dir_>=0&&(fstat(dir_,&st)!=0||!S_ISDIR(st.st_mode)||st.st_uid!=geteuid()||(st.st_mode&0077)!=0)){
        (void)close(dir_);dir_=-1;
    }
}
HostCheckpointFile::~HostCheckpointFile(){if(dir_>=0)(void)close(dir_);}
std::optional<ProvisionCheckpoint> HostCheckpointFile::load_unlocked() noexcept {
    int fd=openat(dir_,name,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0)return {};
    CheckpointBytes data{};bool valid=private_regular(fd);
    if(valid)valid=read(fd,data.data(),data.size())==static_cast<ssize_t>(data.size());
    if(close(fd)!=0)valid=false;
    return valid?decode_checkpoint(data):std::nullopt;
}
std::optional<ProvisionCheckpoint> HostCheckpointFile::load() noexcept {
    Lock lock(dir_);if(!lock.locked)return {};
    return load_unlocked();
}
bool HostCheckpointFile::write_unlocked(ProvisionCheckpoint const& p,bool initial) noexcept {
    auto data=encode_checkpoint(p);if(decode_checkpoint(data)!=p)return false;
    int fd=openat(dir_,temp,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600);
    if(fd<0)return false;
    bool ok=write(fd,data.data(),data.size())==static_cast<ssize_t>(data.size())&&fsync(fd)==0;
    if(close(fd)!=0)ok=false;
    if(ok){
        if(initial){
            // No overwrite even if a file unexpectedly appeared.
            ok=linkat(dir_,temp,dir_,name,0)==0;
            if(ok)ok=unlinkat(dir_,temp,0)==0;
        }else ok=renameat(dir_,temp,dir_,name)==0;
        if(ok)ok=fsync(dir_)==0;
    }
    if(!ok)(void)unlinkat(dir_,temp,0);
    return ok;
}
bool HostCheckpointFile::initialize(ProvisionCheckpoint const& p) noexcept {
    Lock lock(dir_);if(!lock.locked||p.generation||candidate::nonzero_auth_bytes(p.last_epoch))return false;
    return write_unlocked(p,true);
}
bool HostCheckpointFile::replace(ProvisionCheckpoint const& old,ProvisionCheckpoint const& next) noexcept {
    Lock lock(dir_);
    if(!lock.locked||load_unlocked()!=old||old.root!=next.root||old.scope!=next.scope||
       old.generation==std::numeric_limits<std::uint64_t>::max()||next.generation!=old.generation+1)return false;
    return write_unlocked(next,false);
}
ProvisionCheckpointPort HostCheckpointFile::test_port() & noexcept {
    return {this,[](void* p) noexcept{return static_cast<HostCheckpointFile*>(p)->load();},
        [](void* p,ProvisionCheckpoint const& old,ProvisionCheckpoint const& next) noexcept{
            return static_cast<HostCheckpointFile*>(p)->replace(old,next);
        }};
}
}
