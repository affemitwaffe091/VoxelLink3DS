import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.state.BlockState;
public class SurfaceReport {
 public static void main(String[] args) {
  SharedConstants.tryDetectVersion(); Bootstrap.bootStrap();
  for(BlockState state:Block.BLOCK_STATE_REGISTRY){
   Block b=state.getBlock(); var f=state.getFluidState();
   String name=BuiltInRegistries.BLOCK.getKey(b).toString();
   String fluid=BuiltInRegistries.FLUID.getKey(f.getType()).toString();
   if(b.getSpeedFactor()!=1.f||b.getJumpFactor()!=1.f||fluid.endsWith("lava")||name.endsWith("cobweb")||name.endsWith("berry_bush")||name.endsWith("slime_block")||name.endsWith("powder_snow")||name.endsWith("bubble_column"))
    Bootstrap.realStdoutPrintln("SURFACE "+Block.getId(state)+" "+name+" "+b.getSpeedFactor()+" "+b.getJumpFactor()+" "+fluid+" "+f.getOwnHeight());
  }
 }
}
