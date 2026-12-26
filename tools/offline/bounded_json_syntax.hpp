#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace thm::offline {
// Syntax-only offline witness. Limits are fixture parameters, not product
// limits. No allocation, schema, key uniqueness, numeric conversion or trust.
// Strict UTF-8 and paired escaped surrogates; only a complete JSON value.
enum class JsonSyntax : std::uint8_t { valid, malformed, byte_limit, depth_limit, token_limit, invalid_limits };
class BoundedJsonSyntax final {
    std::string_view text_;
    std::size_t at_{},depth_limit_,remaining_;
    JsonSyntax error_{JsonSyntax::malformed};
    [[nodiscard]] constexpr bool more() const noexcept {return at_<text_.size();}
    [[nodiscard]] constexpr char peek() const noexcept {return more()?text_[at_]:'\0';}
    constexpr bool eat(char c) noexcept {
        if(!more()||peek()!=c)return false;
        ++at_;return true;
    }
    constexpr void whitespace() noexcept {
        while(more()&&(peek()==' '||peek()=='\t'||peek()=='\r'||peek()=='\n'))++at_;
    }
    constexpr bool token() noexcept {
        if(!remaining_){error_=JsonSyntax::token_limit;return false;}
        --remaining_;return true;
    }
    [[nodiscard]] static constexpr bool digit(char c) noexcept {return c>='0'&&c<='9';}
    [[nodiscard]] static constexpr int hex(char c) noexcept {
        if(digit(c))return c-'0';
        if(c>='a'&&c<='f')return c-'a'+10;
        if(c>='A'&&c<='F')return c-'A'+10;
        return -1;
    }
    constexpr bool hex4(unsigned& n) noexcept {
        n=0;
        for(unsigned i=0;i<4;++i){
            if(!more())return false;
            auto const h=hex(peek());
            if(h<0)return false;
            n=n*16U+static_cast<unsigned>(h);++at_;
        }
        return true;
    }
    constexpr bool utf8(unsigned lead) noexcept {
        unsigned count{},lo=0x80,hi=0xbf;
        if(lead>=0xc2&&lead<=0xdf)count=1;
        else if(lead>=0xe0&&lead<=0xef){
            count=2;if(lead==0xe0)lo=0xa0;if(lead==0xed)hi=0x9f;
        }else if(lead>=0xf0&&lead<=0xf4){
            count=3;if(lead==0xf0)lo=0x90;if(lead==0xf4)hi=0x8f;
        }else return false;
        for(unsigned i=0;i<count;++i){
            if(!more())return false;
            auto const c=static_cast<unsigned char>(text_[at_++]);
            if(c<lo||c>hi)return false;
            lo=0x80;hi=0xbf;
        }
        return true;
    }
    constexpr bool string() noexcept {
        if(!eat('"'))return false;
        while(more()){
            auto const c=static_cast<unsigned char>(text_[at_++]);
            if(c=='"')return true;
            if(c<0x20)return false;
            if(c>=0x80){if(!utf8(c))return false;continue;}
            if(c!='\\')continue;
            if(!more())return false;
            char const esc=text_[at_++];
            switch(esc){
            case '"':case '\\':case '/':case 'b':case 'f':case 'n':case 'r':case 't':break;
            case 'u':{
                unsigned u{};
                if(!hex4(u))return false;
                if(u>=0xd800&&u<=0xdbff){
                    unsigned low{};
                    if(!eat('\\')||!eat('u')||!hex4(low)||low<0xdc00||low>0xdfff)return false;
                }else if(u>=0xdc00&&u<=0xdfff)return false;
                break;
            }
            default:return false;
            }
        }
        return false;
    }
    constexpr bool literal(std::string_view word) noexcept {
        for(char c:word)if(!eat(c))return false;
        return true;
    }
    constexpr bool number() noexcept {
        (void)eat('-');
        if(!eat('0')){
            if(!digit(peek()))return false;
            do{++at_;}while(digit(peek()));
        }
        if(eat('.')){
            if(!digit(peek()))return false;
            do{++at_;}while(digit(peek()));
        }
        if(eat('e')||eat('E')){
            if(!eat('+'))(void)eat('-');
            if(!digit(peek()))return false;
            do{++at_;}while(digit(peek()));
        }
        return true;
    }
    constexpr bool value(std::size_t depth) noexcept {
        whitespace();
        if(!more()||!token())return false;
        char const c=peek();
        if(c=='"')return string();
        if(c=='t')return literal("true");
        if(c=='f')return literal("false");
        if(c=='n')return literal("null");
        if(c!='{'&&c!='[')return number();
        if(depth>=depth_limit_){error_=JsonSyntax::depth_limit;return false;}
        bool const object=c=='{';
        ++at_;whitespace();
        char const close=object?'}':']';
        if(eat(close))return true;
        for(;;){
            whitespace();
            if(object){
                if(!token()||!string())return false;
                whitespace();if(!eat(':'))return false;
            }
            if(!value(depth+1))return false;
            whitespace();if(eat(close))return true;
            if(!eat(','))return false;
        }
    }
    constexpr BoundedJsonSyntax(std::string_view text,std::size_t depth,std::size_t tokens) noexcept
        :text_(text),depth_limit_(depth),remaining_(tokens){}
public:
    [[nodiscard]] static constexpr JsonSyntax validate(std::string_view text,std::size_t max_bytes,
        std::size_t max_depth,std::size_t max_tokens) noexcept {
        // Cap call stack independent of caller-supplied limits.
        if(!max_bytes||!max_tokens||max_depth>16)return JsonSyntax::invalid_limits;
        if(text.size()>max_bytes)return JsonSyntax::byte_limit;
        BoundedJsonSyntax p(text,max_depth,max_tokens);
        if(!p.value(0))return p.error_;
        p.whitespace();
        return p.more()?JsonSyntax::malformed:JsonSyntax::valid;
    }
    [[nodiscard]] static JsonSyntax validate_bytes(std::span<std::uint8_t const> bytes,
        std::size_t max_bytes,std::size_t max_depth,std::size_t max_tokens) noexcept {
        auto const text=bytes.empty()?std::string_view{}:
            std::string_view(reinterpret_cast<char const*>(bytes.data()),bytes.size());
        return validate(text,max_bytes,max_depth,max_tokens);
    }
};
}
