#include "mod_numeric_animation.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
constexpr size_t max_code=64,max_text=192,max_stack=16;constexpr double limit=1e6;
bool bounded(double v){return std::isfinite(v)&&std::abs(v)<=limit;}
struct Function {std::string_view name;ModNumericOp op;unsigned arity;};
constexpr Function functions[]={{"math.sin",ModNumericOp::sin_deg,1},{"math.cos",ModNumericOp::cos_deg,1},{"math.abs",ModNumericOp::abs,1},{"math.sqrt",ModNumericOp::sqrt,1},{"math.floor",ModNumericOp::floor,1},{"math.ceil",ModNumericOp::ceil,1},{"math.min",ModNumericOp::min,2},{"math.max",ModNumericOp::max,2},{"math.clamp",ModNumericOp::clamp,3},{"math.lerp",ModNumericOp::lerp,3}};
constexpr std::string_view queries[]={"anim_time","life_time","is_moving","is_on_ground","ground_speed","vertical_speed","modified_move_speed","head_y_rotation"};
class Parser {
 std::string_view text_;size_t pos_=0;uint32_t allowed_;ModNumericExpression out_;
 void whitespace(){while(pos_<text_.size()&&(text_[pos_]==' '||text_[pos_]=='\t'))++pos_;}
 char peek(){whitespace();return pos_<text_.size()?text_[pos_]:0;}
 bool consume(char c){if(peek()!=c)return false;++pos_;return true;}
 bool emit(ModNumericOp op,uint8_t argument=0,double number=0){if(out_.code.size()>=max_code)return false;out_.code.push_back({op,argument,number});return true;}
 static bool digit(char c){return c>='0'&&c<='9';}
 static bool identifier(char c){return(c>='a'&&c<='z')||digit(c)||c=='_'||c=='.';}
 bool number(){double value=0,base=1;bool seen=false,fraction=false;unsigned count=0;while(pos_<text_.size()){char c=text_[pos_];if(c=='.'&&!fraction){fraction=true;++pos_;continue;}if(!digit(c))break;if(++count>16)return false;seen=true;++pos_;if(fraction){base*=.1;value+=(c-'0')*base;}else value=value*10+c-'0';if(!bounded(value))return false;}return seen&&emit(ModNumericOp::constant,0,value);}
 bool primary(unsigned depth){if(depth>8)return false;const char c=peek();if(c=='('){++pos_;return expression(depth+1)&&consume(')');}if(digit(c)||c=='.')return number();
  const size_t start=pos_;while(pos_<text_.size()&&identifier(text_[pos_]))++pos_;auto name=text_.substr(start,pos_-start);if(name.empty()||name.size()>48)return false;
  if(name.rfind("query.",0)==0||name.rfind("q.",0)==0){auto q=name.substr(name[1]=='.'?2:6);for(unsigned i=0;i<sizeof(queries)/sizeof(queries[0]);++i)if(q==queries[i]){const auto bit=1u<<i;if(!(allowed_&bit))return false;out_.queries|=bit;return emit(ModNumericOp::query,uint8_t(i));}return false;}
  for(const auto& f:functions)if(name==f.name){if(!consume('('))return false;for(unsigned i=0;i<f.arity;++i){if(i&&!consume(','))return false;if(!expression(depth+1))return false;}return consume(')')&&emit(f.op);}
  return false;
 }
 bool unary(unsigned depth){if(depth>8)return false;if(consume('-'))return unary(depth+1)&&emit(ModNumericOp::neg);if(consume('+'))return unary(depth+1);return primary(depth);}
 bool term(unsigned depth){if(!unary(depth))return false;for(;;){char c=peek();ModNumericOp op;if(c=='*')op=ModNumericOp::mul;else if(c=='/')op=ModNumericOp::div;else if(c=='%')op=ModNumericOp::rem;else return true;++pos_;if(!unary(depth)||!emit(op))return false;}}
 bool expression(unsigned depth){if(!term(depth))return false;for(;;){char c=peek();ModNumericOp op;if(c=='+')op=ModNumericOp::add;else if(c=='-')op=ModNumericOp::sub;else return true;++pos_;if(!term(depth)||!emit(op))return false;}}
public:
 Parser(std::string_view t,uint32_t allowed):text_(t),allowed_(allowed){}
 bool run(ModNumericExpression& result){if(!expression(0)||peek()!=0||pos_!=text_.size()||out_.code.empty())return false;result=std::move(out_);return true;}
};
unsigned arity(ModNumericOp op){switch(op){case ModNumericOp::constant:case ModNumericOp::query:return 0;case ModNumericOp::neg:case ModNumericOp::sin_deg:case ModNumericOp::cos_deg:case ModNumericOp::abs:case ModNumericOp::sqrt:case ModNumericOp::floor:case ModNumericOp::ceil:return 1;case ModNumericOp::add:case ModNumericOp::sub:case ModNumericOp::mul:case ModNumericOp::div:case ModNumericOp::rem:case ModNumericOp::min:case ModNumericOp::max:return 2;case ModNumericOp::clamp:case ModNumericOp::lerp:return 3;default:return 99;}}
}
bool compile_mod_numeric_expression(std::string_view text,uint32_t allowed,ModNumericExpression& out){if(text.empty()||text.size()>max_text||allowed&~mod_numeric_query_mask)return false;for(unsigned char c:text)if((c<32&&c!='\t')||c>126)return false;ModNumericExpression candidate;if(!Parser(text,allowed).run(candidate))return false;unsigned depth=0;for(auto i:candidate.code){auto n=arity(i.op);if(n>depth)return false;depth-=n;if(++depth>max_stack)return false;}if(depth!=1)return false;out=std::move(candidate);return true;}
bool evaluate_mod_numeric_expression(const ModNumericExpression& expr,const ModNumericQueries& q,double& out){if(expr.code.empty()||expr.code.size()>max_code||expr.queries&~q.known||q.known&~mod_numeric_query_mask)return false;std::array<double,max_stack> stack{};size_t depth=0;uint32_t seen=0;constexpr double radians=0.01745329251994329577;
 for(const auto& i:expr.code){const unsigned n=arity(i.op);if(n>depth||depth-n>=stack.size())return false;double value=0;const auto start=depth-n;const double a=stack[start],b=n>=2?stack[start+1]:0,c=n>=3?stack[start+2]:0;
  switch(i.op){case ModNumericOp::constant:value=i.number;break;case ModNumericOp::query:if(i.argument>=q.value.size()||!(q.known&(1u<<i.argument)))return false;seen|=1u<<i.argument;value=q.value[i.argument];break;case ModNumericOp::add:value=a+b;break;case ModNumericOp::sub:value=a-b;break;case ModNumericOp::mul:value=a*b;break;case ModNumericOp::div:if(b==0)return false;value=a/b;break;case ModNumericOp::rem:if(b==0)return false;value=std::fmod(a,b);break;case ModNumericOp::neg:value=-a;break;case ModNumericOp::sin_deg:value=std::sin(std::remainder(a,360.)*radians);break;case ModNumericOp::cos_deg:value=std::cos(std::remainder(a,360.)*radians);break;case ModNumericOp::abs:value=std::abs(a);break;case ModNumericOp::sqrt:if(a<0)return false;value=std::sqrt(a);break;case ModNumericOp::floor:value=std::floor(a);break;case ModNumericOp::ceil:value=std::ceil(a);break;case ModNumericOp::min:value=std::min(a,b);break;case ModNumericOp::max:value=std::max(a,b);break;case ModNumericOp::clamp:if(b>c)return false;value=std::clamp(a,b,c);break;case ModNumericOp::lerp:value=a+(b-a)*c;break;default:return false;}
  if(!bounded(value))return false;
  stack[start]=value;depth=start+1;
 }if(depth!=1||seen!=expr.queries)return false;out=stack[0];return true;}
}
