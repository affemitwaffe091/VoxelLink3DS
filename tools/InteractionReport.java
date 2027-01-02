import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.state.BlockBehaviour;
import net.minecraft.world.item.Item;
import net.minecraft.core.component.DataComponents;
public class InteractionReport {
 static boolean overrides(Class<?> c,Class<?> base,String... names){
  for(;c!=null&&c!=base;c=c.getSuperclass()) for(var m:c.getDeclaredMethods())for(String n:names)if(m.getName().equals(n))return true;
  return false;
 }
 public static void main(String[] args) {
  SharedConstants.tryDetectVersion(); Bootstrap.bootStrap();
  for(Block b:BuiltInRegistries.BLOCK){
   boolean interactive=overrides(b.getClass(),BlockBehaviour.class,"useWithoutItem","useItemOn");
   if(interactive)Bootstrap.realStdoutPrintln("INTERACTIVE "+BuiltInRegistries.BLOCK.getKey(b));
  }
  for(Item i:BuiltInRegistries.ITEM){
   boolean continuous=overrides(i.getClass(),Item.class,"getUseDuration");
   if(continuous)Bootstrap.realStdoutPrintln("HELD_USE "+BuiltInRegistries.ITEM.getId(i)+" "+BuiltInRegistries.ITEM.getKey(i));
   if(overrides(i.getClass(),Item.class,"useOn"))Bootstrap.realStdoutPrintln("USE_ON "+BuiltInRegistries.ITEM.getId(i)+" "+BuiltInRegistries.ITEM.getKey(i));
  }
 }
}
