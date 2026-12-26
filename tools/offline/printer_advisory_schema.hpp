#pragma once
#include "bounded_json_syntax.hpp"
#include "printer_advisory_model.hpp"
#include <array>
#include <limits>

namespace thm::offline {
// Internal synthetic normalized schema, NOT a Bambu/Klipper/Snapmaker/Prusa
// wire protocol. A trusted composition supplies expected session identity.
// Syntax validation first, then closed typed schema; no implicit defaults.
class PrinterAdvisorySchema final {
    std::string_view text_;
    std::size_t at_{};
    constexpr char peek() const noexcept{return at_<text_.size()?text_[at_]:'\0';}
    constexpr void ws() noexcept {
        while(peek()==' '||peek()=='\t'||peek()=='\n'||peek()=='\r')++at_;
    }
    constexpr bool eat(char c) noexcept {
        ws();if(at_==text_.size()||peek()!=c)return false;
        ++at_;return true;
    }
    static constexpr int hex(char c) noexcept {
        if(c>='0'&&c<='9')return c-'0';
        if(c>='a'&&c<='f')return c-'a'+10;
        if(c>='A'&&c<='F')return c-'A'+10;
        return -1;
    }
    struct Word {
        std::array<char,24> bytes{};
        std::size_t size{};
        constexpr std::string_view view() const noexcept{return {bytes.data(),size};}
    };
    // All schema keys and enumeration values are printable ASCII. Decode
    // equivalent escaped ASCII keys before matching and duplicate checks.
    constexpr std::optional<Word> word() noexcept {
        if(!eat('"'))return {};
        Word w;
        while(at_<text_.size()){
            unsigned c=static_cast<unsigned char>(text_[at_++]);
            if(c=='"')return w;
            if(c=='\\'){
                if(at_==text_.size()||text_[at_++]!='u')return {};
                c=0;
                for(unsigned i=0;i<4;++i){
                    if(at_==text_.size())return {};
                    int const h=hex(text_[at_++]);if(h<0)return {};
                    c=c*16U+static_cast<unsigned>(h);
                }
            }
            if(c<32||c>126||w.size==w.bytes.size())return {};
            w.bytes[w.size++]=static_cast<char>(c);
        }
        return {};
    }
    constexpr std::optional<std::uint64_t> magnitude() noexcept {
        ws();if(peek()<'0'||peek()>'9')return {};
        std::uint64_t n{};
        while(peek()>='0'&&peek()<='9'){
            auto const digit=static_cast<std::uint64_t>(peek()-'0');
            if(n>(std::numeric_limits<std::uint64_t>::max()-digit)/10)return {};
            n=n*10+digit;++at_;
        }
        return n;
    }
    constexpr bool null_value() noexcept {
        ws();if(text_.substr(at_,4)!="null")return false;
        at_+=4;return true;
    }
    constexpr std::optional<std::int32_t> signed_integer() noexcept {
        bool const negative=eat('-');
        auto n=magnitude();if(!n)return {};
        constexpr auto top=static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max());
        if(*n>top+static_cast<unsigned>(negative))return {};
        if(negative&&*n==top+1)return std::numeric_limits<std::int32_t>::min();
        auto v=static_cast<std::int32_t>(*n);
        return negative?-v:v;
    }
    constexpr std::optional<PrinterProvider> provider() noexcept {
        auto w=word();if(!w)return {};
        auto s=w->view();
        if(s=="bambu")return PrinterProvider::bambu;
        if(s=="klipper")return PrinterProvider::klipper;
        if(s=="snapmaker")return PrinterProvider::snapmaker;
        if(s=="prusa")return PrinterProvider::prusa;
        return {};
    }
    constexpr std::optional<PrinterActivity> activity() noexcept {
        auto w=word();if(!w)return {};
        auto s=w->view();
        if(s=="idle")return PrinterActivity::idle;
        if(s=="printing")return PrinterActivity::printing;
        if(s=="paused")return PrinterActivity::paused;
        if(s=="fault")return PrinterActivity::fault;
        return {};
    }
    constexpr std::optional<std::uint16_t> progress() noexcept {
        auto n=magnitude();
        if(!n||*n>1000)return {};
        return static_cast<std::uint16_t>(*n);
    }
    template<class T,class Read> constexpr bool field(AdvisoryPatch<T>& out,Read read) noexcept {
        if(!eat('{'))return false;
        AdvisoryField<T> f{};
        unsigned mask{};
        for(;;){
            auto k=word();if(!k||!eat(':'))return false;
            unsigned bit{};
            if(k->view()=="at"){
                bit=1;auto n=magnitude();if(!n)return false;f.observed_at=*n;
            }else if(k->view()=="value"){
                bit=2;if(!null_value()){f.value=(this->*read)();if(!f.value)return false;}
            }else return false;
            if(mask&bit)return false;
            mask|=bit;
            if(eat('}'))break;
            if(!eat(','))return false;
        }
        if(mask!=3)return false;
        out=f;return true;
    }
    constexpr std::optional<PrinterPatch> parse(PrinterSession expected) noexcept {
        if(!eat('{'))return {};
        PrinterPatch p{};
        unsigned mask{};
        for(;;){
            auto k=word();if(!k||!eat(':'))return {};
            auto s=k->view();unsigned bit{};
            if(s=="provider"){bit=1;auto v=provider();if(!v)return {};p.identity.source.provider=*v;}
            else if(s=="model"||s=="firmware"||s=="link"||s=="session"||s=="sequence"){
                auto v=magnitude();if(!v||!*v)return {};
                if(s=="model"){bit=2;p.identity.source.model=*v;}
                else if(s=="firmware"){bit=4;p.identity.source.firmware=*v;}
                else if(s=="link"){bit=8;p.identity.link=*v;}
                else if(s=="session"){bit=16;p.identity.session=*v;}
                else{bit=32;p.sequence=*v;}
            }else if(s=="activity"){bit=64;if(!field(p.activity,&PrinterAdvisorySchema::activity))return {};}
            else if(s=="progress_permille"){bit=128;if(!field(p.progress_permille,&PrinterAdvisorySchema::progress))return {};}
            else if(s=="chamber_milli_c"){bit=256;if(!field(p.chamber_milli_c,&PrinterAdvisorySchema::signed_integer))return {};}
            else return {};
            if(mask&bit)return {};
            mask|=bit;
            if(eat('}'))break;
            if(!eat(','))return {};
        }
        ws();
        if(at_!=text_.size()||(mask&63)!=63||!(mask&448)||p.identity!=expected)return {};
        return p;
    }
    explicit constexpr PrinterAdvisorySchema(std::string_view text) noexcept:text_(text){}
public:
    [[nodiscard]] static constexpr std::optional<PrinterPatch> decode(
        std::string_view text,PrinterSession expected) noexcept {
        // Fixture budgets only; closed schema has two container levels.
        if(BoundedJsonSyntax::validate(text,1024,2,64)!=JsonSyntax::valid)return {};
        return PrinterAdvisorySchema(text).parse(expected);
    }
};
}
