import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.*;
import net.minecraft.core.component.*;
import net.minecraft.core.registries.Registries;
import net.minecraft.resources.*;
import net.minecraft.util.HashOps;
import net.minecraft.world.item.DyeColor;
import net.minecraft.world.level.block.entity.BannerPattern;
import net.minecraft.world.level.block.entity.BannerPatternLayers;
import net.minecraft.network.RegistryFriendlyByteBuf;
import com.mojang.serialization.Lifecycle;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import java.util.*;
public final class BannerComponentWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  // Neutral local registry: reference identity is the factual resource key, value
  // body deliberately irrelevant. No proprietary resource or live server data.
  var reg=new MappedRegistry<BannerPattern>(Registries.BANNER_PATTERN,Lifecycle.stable());
  var a=reg.register(ResourceKey.create(Registries.BANNER_PATTERN,Identifier.parse("minecraft:stripe_bottom")),new BannerPattern(Identifier.parse("qa:neutral_a"),"qa.a"),RegistrationInfo.BUILT_IN);
  var b=reg.register(ResourceKey.create(Registries.BANNER_PATTERN,Identifier.parse("minecraft:cross")),new BannerPattern(Identifier.parse("qa:neutral_b"),"qa.b"),RegistrationInfo.BUILT_IN);
  reg.freeze();var access=new RegistryAccess.ImmutableRegistryAccess(List.of(reg));var ops=RegistryOps.create(HashOps.CRC32C_INSTANCE,access);
  for(var layers:List.of(List.<BannerPatternLayers.Layer>of(),List.of(new BannerPatternLayers.Layer(a,DyeColor.WHITE)),List.of(new BannerPatternLayers.Layer(a,DyeColor.RED)),List.of(new BannerPatternLayers.Layer(a,DyeColor.RED),new BannerPatternLayers.Layer(b,DyeColor.BLUE)),List.of(new BannerPatternLayers.Layer(b,DyeColor.BLUE),new BannerPatternLayers.Layer(a,DyeColor.RED)))){
   var v=new BannerPatternLayers(layers);var out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);BannerPatternLayers.STREAM_CODEC.encode(out,v);
   String row=layers.stream().map(l->l.pattern().unwrapKey().get().identifier()+":"+l.color().getName()).reduce("",(x,y)->x+";"+y);
   Bootstrap.realStdoutPrintln("BANNER_HASH\t"+row+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.BANNER_PATTERNS,v).encodeValue(ops).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(out));out.release();
  }
 }
}
