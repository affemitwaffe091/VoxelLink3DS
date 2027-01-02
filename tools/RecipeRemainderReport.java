import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.item.Item;
import net.minecraft.world.item.ItemStackTemplate;
public class RecipeRemainderReport {
 public static void main(String[] args) {
  SharedConstants.tryDetectVersion(); Bootstrap.bootStrap();
  for(Item item:BuiltInRegistries.ITEM){
   ItemStackTemplate r=item.getCraftingRemainder();
   if(r!=null)Bootstrap.realStdoutPrintln("REMAINDER "+BuiltInRegistries.ITEM.getId(item)+" "+BuiltInRegistries.ITEM.getId(r.item().value())+" "+r.count()+" "+r.components().isEmpty());
  }
 }
}
