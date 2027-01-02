import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.*;
import net.minecraft.core.component.*;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.network.chat.Component;
import net.minecraft.server.network.Filterable;
import net.minecraft.world.item.component.*;
import net.minecraft.resources.RegistryOps;
import net.minecraft.util.HashOps;
import java.util.*;
public final class BookHashWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();var access=RegistryAccess.fromRegistryOfRegistries(BuiltInRegistries.REGISTRY);var ops=RegistryOps.create(HashOps.CRC32C_INSTANCE,access);
  var empty=new WritableBookContent(List.of());var one=new WritableBookContent(List.of(Filterable.passThrough("Neutral page")));var two=new WritableBookContent(List.of(Filterable.passThrough("Neutral page"),new Filterable<>("Raw page",Optional.of("Filtered page"))));var unicode=new WritableBookContent(List.of(Filterable.passThrough("ä 🌲")));
  int i=0;for(var v:List.of(empty,one,two,unicode))Bootstrap.realStdoutPrintln("WRITABLE_HASH\t"+(i++)+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.WRITABLE_BOOK_CONTENT,v).encodeValue(ops).getOrThrow().asInt(),16));
  var e=new WrittenBookContent(Filterable.passThrough("Title"),"Author",0,List.of(),false);var a=new WrittenBookContent(Filterable.passThrough("Title"),"Author",0,List.of(Filterable.passThrough(Component.literal("Neutral page"))),false);var b=new WrittenBookContent(new Filterable<>("Raw title",Optional.of("Safe title")),"Neutral author",1,List.of(Filterable.passThrough(Component.literal("Neutral page")),new Filterable<>(Component.literal("Raw page"),Optional.of(Component.literal("Filtered page")))),true);var u=new WrittenBookContent(Filterable.passThrough("ä"),"Ü",2,List.of(Filterable.passThrough(Component.literal("ä 🌲"))),true);
  i=0;for(var v:List.of(e,a,b,u))Bootstrap.realStdoutPrintln("WRITTEN_HASH\t"+(i++)+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.WRITTEN_BOOK_CONTENT,v).encodeValue(ops).getOrThrow().asInt(),16));
 }
}
