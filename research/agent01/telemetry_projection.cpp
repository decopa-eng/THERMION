// Ajan 01: independently written, offline research prototype. Not production code.
// ASCII-only JSON subset. No network, device, output control, or vendor source.
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>
using SV=std::string_view;
constexpr std::size_t Limit=32768;
constexpr unsigned Depth=12;
enum class State:unsigned { unknown,idle,running,pause,prepare,finish,failed,slicing };
struct Projection { double chamber=0; State state=State::unknown; unsigned msg=0; bool has_chamber=false,has_state=false,has_msg=false; };
struct Parser {
 SV input; std::size_t pos=0; Projection temp{};
 void ws(){while(pos<input.size()&&(input[pos]==' '||input[pos]=='\n'||input[pos]=='\r'||input[pos]=='\t'))++pos;}
 char peek(){ws();return pos<input.size()?input[pos]:'\0';}
 bool take(char c){if(peek()!=c)return false;++pos;return true;}
 bool str(SV& out,bool plain){
  if(!take('"'))return false;
  auto begin=pos;
  while(pos<input.size()){
   unsigned char c=static_cast<unsigned char>(input[pos++]);
   if(c=='"'){out=input.substr(begin,pos-begin-1);return true;}
   if(c<32||c>=127)return false;
   if(c=='\\'){
    if(plain||pos==input.size())return false;
    char e=input[pos++];if(SV("\"\\/bfnrt").find(e)==SV::npos)return false;
   }
  }return false;
 }
 static bool digit(char c){return c>='0'&&c<='9';}
 bool num(SV& out){
  ws();auto begin=pos;
  if(pos<input.size()&&input[pos]=='-')++pos;
  if(pos==input.size()||!digit(input[pos]))return false;
  if(input[pos]=='0')++pos;else while(pos<input.size()&&digit(input[pos]))++pos;
  if(pos<input.size()&&input[pos]=='.'){++pos;auto p=pos;while(pos<input.size()&&digit(input[pos]))++pos;if(pos==p)return false;}
  if(pos<input.size()&&(input[pos]=='e'||input[pos]=='E')){++pos;if(pos<input.size()&&(input[pos]=='+'||input[pos]=='-'))++pos;auto p=pos;while(pos<input.size()&&digit(input[pos]))++pos;if(pos==p)return false;}
  out=input.substr(begin,pos-begin);return true;
 }
 bool literal(SV s){ws();if(input.substr(pos,s.size())!=s)return false;pos+=s.size();return true;}
 bool value(unsigned d){
  if(d>Depth)return false;
  switch(peek()){
   case '{': {++pos;if(take('}'))return true;do{SV k;if(!str(k,true)||!take(':')||!value(d+1))return false;}while(take(','));return take('}');}
   case '[': {++pos;if(take(']'))return true;do{if(!value(d+1))return false;}while(take(','));return take(']');}
   case '"': {SV s;return str(s,false);}
   case 't':return literal("true");case 'f':return literal("false");case 'n':return literal("null");
   default:{SV n;return num(n);}
  }
 }
 static State state(SV s){
  constexpr std::array<SV,7> names={"IDLE","RUNNING","PAUSE","PREPARE","FINISH","FAILED","SLICING"};
  for(unsigned i=0;i<names.size();++i)if(s==names[i])return static_cast<State>(i+1);
  return State::unknown;
 }
 bool print(){
  if(!take('{'))return false;
  unsigned seen=0;
  if(take('}'))return false;
  do{
   SV k;if(!str(k,true)||!take(':'))return false;
   unsigned bit=k=="command"?1:k=="msg"?2:k=="chamber_temper"?4:k=="gcode_state"?8:0;
   if(bit&&(seen&bit))return false;
   seen|=bit;
   if(bit==1){SV s;if(!str(s,true)||s!="push_status")return false;}
   else if(bit==2){SV n;if(!num(n)||(n!="0"&&n!="1"))return false;temp.has_msg=true;temp.msg=static_cast<unsigned>(n[0]-'0');}
   else if(bit==4){
    SV n;if(!num(n))return false;
    auto r=std::from_chars(n.data(),n.data()+n.size(),temp.chamber,std::chars_format::general);
    if(r.ec!=std::errc{}||r.ptr!=n.data()+n.size()||!std::isfinite(temp.chamber))return false;
    temp.has_chamber=true;
   }else if(bit==8){SV s;if(!str(s,true)||s.empty())return false;temp.has_state=true;temp.state=state(s);}
   else if(!value(2))return false;
  }while(take(','));
  return take('}')&&(seen&1);
 }
 bool root(){
  if(input.size()>Limit||!take('{'))return false;
  bool seen=false;if(take('}'))return false;
  do{
   SV k;if(!str(k,true)||!take(':'))return false;
   if(k=="print"){if(seen||!print())return false;seen=true;}
   else if(!value(1))return false;
  }while(take(','));
  if(!take('}'))return false;
  ws();return seen&&pos==input.size();
 }
};
bool project(SV s,Projection& dest){Parser p{s};if(!p.root())return false;dest=p.temp;return true;}
int main(int argc,char** argv){
 if(argc==2&&SV(argv[1])=="--bench"){
  std::cout<<"projection_bytes="<<sizeof(Projection)<<" parser_object_bytes="<<sizeof(Parser)<<" input_limit="<<Limit<<" recursion_limit="<<Depth<<"\n";
  for(unsigned n:{0u,128u,1024u,4096u,8192u,16384u}){
   std::string s="{\"print\":{\"command\":\"push_status\",\"msg\":0,\"chamber_temper\":25,\"gcode_state\":\"IDLE\",\"extension\":\""+std::string(n,'x')+"\"}}";
   constexpr unsigned loops=10000;unsigned good=0;double checksum=0;
   auto start=std::chrono::steady_clock::now();
   for(unsigned i=0;i<loops;++i){Projection p;good+=project(s,p);checksum+=p.chamber;}
   auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
   if(good!=loops||checksum!=25.0*loops)return 3;
   std::cout<<"BENCH bytes="<<s.size()<<" iterations="<<loops<<" elapsed_us="<<us<<" accepted="<<good<<"\n";
  }return 0;
 }
 std::array<char,Limit+1> b{};
 std::cin.read(b.data(),static_cast<std::streamsize>(b.size()));
 Projection p; p.chamber=123.0; p.has_chamber=true;
 bool ok=project(SV(b.data(),static_cast<std::size_t>(std::cin.gcount())),p);
 if(!ok){if(p.chamber!=123.0||!p.has_chamber)return 4;std::cout<<"reject\n";return 0;}
 std::cout<<"ok "<<p.has_chamber<<" "<<std::setprecision(17)<<p.chamber<<" "<<p.has_state<<" "<<static_cast<unsigned>(p.state)<<" "<<p.has_msg<<" "<<p.msg<<"\n";
}
