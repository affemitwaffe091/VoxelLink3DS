import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.BlockPos;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.level.EmptyBlockGetter;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.shapes.VoxelShape;
public final class ExportDynamicShapes {
 static String boxes(VoxelShape s){var b=new StringBuilder();for(AABB a:s.toAabbs()){if(b.length()>0)b.append(';');b.append(a.minX).append(',').append(a.minY).append(',').append(a.minZ).append(',').append(a.maxX).append(',').append(a.maxY).append(',').append(a.maxZ);}return b.toString();}
 public static void main(String[] args)throws Exception {SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  for(String row:new String[]{"ScaffoldingBlock:SHAPE_STABLE","ScaffoldingBlock:SHAPE_UNSTABLE_BOTTOM","ScaffoldingBlock:SHAPE_BELOW_BLOCK","PowderSnowBlock:FALLING_COLLISION_SHAPE"}){
   String[] names=row.split(":");var c=Class.forName("net.minecraft.world.level.block."+names[0]);var f=c.getDeclaredField(names[1]);f.setAccessible(true);
   Bootstrap.realStdoutPrintln("CONTEXT_CONSTANT\t"+row+"\t"+boxes((VoxelShape)f.get(null)));
  }
  for(BlockState s:Block.BLOCK_STATE_REGISTRY){
  if(!s.getBlock().hasDynamicShape())continue;String n=BuiltInRegistries.BLOCK.getKey(s.getBlock()).toString();
  var p=BlockPos.ZERO;try{Bootstrap.realStdoutPrintln("DYNAMIC_SHAPE\t"+Block.getId(s)+"\t"+n+"\t"+s.getFluidState().getOwnHeight()+"\t"+boxes(s.getCollisionShape(EmptyBlockGetter.INSTANCE,p))+"\t"+boxes(s.getShape(EmptyBlockGetter.INSTANCE,p)));}catch(RuntimeException e){Bootstrap.realStdoutPrintln("DYNAMIC_HELD\t"+Block.getId(s)+"\t"+n);}
 }}
}
