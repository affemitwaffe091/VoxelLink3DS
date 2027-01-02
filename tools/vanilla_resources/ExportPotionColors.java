import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.item.alchemy.PotionContents;
/** Independent offline observation of factual default RGB through official local API. */
public class ExportPotionColors {
 public static void main(String[] args) {
  SharedConstants.tryDetectVersion(); Bootstrap.bootStrap();
  BuiltInRegistries.POTION.listElements().forEach(p -> {
   int rgb = new PotionContents(p).getColor() & 0xffffff;
   Bootstrap.realStdoutPrintln(String.format("VLC_POTION_COLOR\t%d\t%s\t%06x",BuiltInRegistries.POTION.getId(p.value()),p.unwrapKey().get().identifier(),rgb));
  });
  Bootstrap.realStdoutPrintln(String.format("VLC_EMPTY_POTION_COLOR\t%06x",PotionContents.EMPTY.getColor()&0xffffff));
 }
}
