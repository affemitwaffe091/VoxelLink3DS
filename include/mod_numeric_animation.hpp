#pragma once
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>
namespace mc {
// Deliberately restricted read-only arithmetic for audited animation assets.
// This is not a general Molang interpreter: no variables, assignments, loops,
// arbitrary calls, script execution, randomness or unknown-query defaults.
enum class ModNumericQuery:uint8_t {anim_time,life_time,is_moving,is_on_ground,ground_speed,vertical_speed,modified_move_speed,head_y_rotation,count};
constexpr uint32_t mod_numeric_query_bit(ModNumericQuery q){return 1u<<unsigned(q);}
constexpr uint32_t mod_numeric_query_mask=(1u<<unsigned(ModNumericQuery::count))-1;
struct ModNumericQueries {uint32_t known=0;std::array<double,unsigned(ModNumericQuery::count)> value{};};
enum class ModNumericOp:uint8_t {constant,query,add,sub,mul,div,rem,neg,sin_deg,cos_deg,abs,sqrt,floor,ceil,min,max,clamp,lerp};
struct ModNumericInstruction {ModNumericOp op;uint8_t argument=0;double number=0;};
struct ModNumericExpression {std::vector<ModNumericInstruction> code;uint32_t queries=0;};
bool compile_mod_numeric_expression(std::string_view,uint32_t allowed_queries,ModNumericExpression&);
bool evaluate_mod_numeric_expression(const ModNumericExpression&,const ModNumericQueries&,double&);
}
