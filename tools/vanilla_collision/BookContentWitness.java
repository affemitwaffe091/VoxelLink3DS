import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.*;
import net.minecraft.core.component.*;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.network.chat.Component;
import net.minecraft.server.network.Filterable;
import net.minecraft.world.item.component.*;
import net.minecraft.world.inventory.MenuType;
import net.minecraft.network.RegistryFriendlyByteBuf;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import java.util.*;
public final class BookContentWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();var access=RegistryAccess.fromRegistryOfRegistries(BuiltInRegistries.REGISTRY);
  var write=new WritableBookContent(List.of(Filterable.passThrough("Neutral page"),new Filterable<>("Raw page",Optional.of("Filtered page"))));var a=Unpooled.buffer();WritableBookContent.STREAM_CODEC.encode(a,write);Bootstrap.realStdoutPrintln("WRITABLE\t"+ByteBufUtil.hexDump(a));a.release();
  var read=new WrittenBookContent(new Filterable<>("Raw title",Optional.of("Safe title")),"Neutral author",1,List.of(Filterable.passThrough(Component.literal("Neutral page")),new Filterable<>(Component.literal("Raw page"),Optional.of(Component.literal("Filtered page")))),true);var b=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);WrittenBookContent.STREAM_CODEC.encode(b,read);Bootstrap.realStdoutPrintln("WRITTEN\t"+ByteBufUtil.hexDump(b));b.release();
  Bootstrap.realStdoutPrintln("LECTERN\t"+BuiltInRegistries.MENU.getId(MenuType.LECTERN));
 }
}
