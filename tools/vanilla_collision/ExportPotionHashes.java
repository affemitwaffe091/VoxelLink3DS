import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.core.component.DataComponents;
import net.minecraft.core.component.TypedDataComponent;
import net.minecraft.world.item.alchemy.PotionContents;
import net.minecraft.util.HashOps;
/** Independent offline observation of base potion hashes through public API. */
public class ExportPotionHashes {public static void main(String[] args){
 SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
 BuiltInRegistries.POTION.listElements().forEach(p->{var v=new PotionContents(p);
  int hash=new TypedDataComponent<>(DataComponents.POTION_CONTENTS,v).encodeValue(HashOps.CRC32C_INSTANCE).getOrThrow().asInt();
  System.out.printf("VLCPOTION\t%d\t%s\t%08x%n",BuiltInRegistries.POTION.getId(p.value()),p.unwrapKey().get().identifier(),hash);
 });
}}
