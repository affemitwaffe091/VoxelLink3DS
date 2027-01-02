import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.util.List;
import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.BlockPos;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.level.EmptyBlockGetter;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.shapes.VoxelShape;
public final class ExportStaticShapes {
 static String boxes(VoxelShape s) {
  StringBuilder out=new StringBuilder();
  for(AABB b:s.toAabbs()){
   if(out.length()!=0)out.append(';');
   out.append(b.minX).append(',').append(b.minY).append(',').append(b.minZ).append(',').append(b.maxX).append(',').append(b.maxY).append(',').append(b.maxZ);
  }
  return out.toString();
 }
 public static void main(String[] args)throws Exception {
  SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  for(BlockState s:Block.BLOCK_STATE_REGISTRY){
   int id=Block.getId(s);String name=BuiltInRegistries.BLOCK.getKey(s.getBlock()).toString();
   if(s.getBlock().hasDynamicShape()||s.hasOffsetFunction()){
    if(s.hasOffsetFunction()&&!s.getBlock().hasDynamicShape()&&s.getCollisionShape(EmptyBlockGetter.INSTANCE,BlockPos.ZERO).isEmpty()&&s.getCollisionShape(EmptyBlockGetter.INSTANCE,new BlockPos(17,63,-29)).isEmpty()){
     Bootstrap.realStdoutPrintln("OFFSET_PASSABLE\t"+id+"\t"+name+"\t"+s.getBlock().getFriction());continue;
    }
    Bootstrap.realStdoutPrintln("SHAPE_SKIP\t"+id+"\t"+name+"\t"+(s.hasOffsetFunction()?"offset":"dynamic"));continue;
   }
   try{
    var f=s.getFluidState();String fluid=BuiltInRegistries.FLUID.getKey(f.getType()).toString();
    float water=fluid.endsWith("water")?f.getOwnHeight():0;
    String collision=boxes(s.getCollisionShape(EmptyBlockGetter.INSTANCE,BlockPos.ZERO));String selection=boxes(s.getShape(EmptyBlockGetter.INSTANCE,BlockPos.ZERO));
    var other=new BlockPos(17,63,-29);
    if(!collision.equals(boxes(s.getCollisionShape(EmptyBlockGetter.INSTANCE,other)))||!selection.equals(boxes(s.getShape(EmptyBlockGetter.INSTANCE,other)))){
     Bootstrap.realStdoutPrintln("SHAPE_SKIP\t"+id+"\t"+name+"\tposition");continue;
    }
    Bootstrap.realStdoutPrintln("STATIC_SHAPE\t"+id+"\t"+name+"\t"+s.getBlock().getFriction()+"\t"+water+"\t"+collision+"\t"+selection);
   }catch(RuntimeException err){Bootstrap.realStdoutPrintln("SHAPE_SKIP\t"+id+"\t"+name+"\tcontext");}
  }
 }
}
