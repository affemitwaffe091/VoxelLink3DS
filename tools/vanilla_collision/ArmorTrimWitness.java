import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.*;
import net.minecraft.core.component.*;
import net.minecraft.core.registries.Registries;
import net.minecraft.resources.*;
import net.minecraft.util.HashOps;
import net.minecraft.world.item.equipment.trim.*;
import net.minecraft.network.chat.Component;
import net.minecraft.network.RegistryFriendlyByteBuf;
import com.mojang.serialization.Lifecycle;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import java.util.*;
public final class ArmorTrimWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  var materials=new MappedRegistry<TrimMaterial>(Registries.TRIM_MATERIAL,Lifecycle.stable());
  var patterns=new MappedRegistry<TrimPattern>(Registries.TRIM_PATTERN,Lifecycle.stable());
  var gold=materials.register(ResourceKey.create(Registries.TRIM_MATERIAL,Identifier.parse("minecraft:gold")),new TrimMaterial(Identifier.parse("qa:neutral_a"),Component.literal("neutral")),RegistrationInfo.BUILT_IN);
  var copper=materials.register(ResourceKey.create(Registries.TRIM_MATERIAL,Identifier.parse("minecraft:copper")),new TrimMaterial(Identifier.parse("qa:neutral_b"),Component.literal("neutral")),RegistrationInfo.BUILT_IN);
  var sentry=patterns.register(ResourceKey.create(Registries.TRIM_PATTERN,Identifier.parse("minecraft:sentry")),new TrimPattern(Identifier.parse("qa:neutral_c"),Component.literal("neutral"),false),RegistrationInfo.BUILT_IN);
  var coast=patterns.register(ResourceKey.create(Registries.TRIM_PATTERN,Identifier.parse("minecraft:coast")),new TrimPattern(Identifier.parse("qa:neutral_d"),Component.literal("neutral"),false),RegistrationInfo.BUILT_IN);
  materials.freeze();patterns.freeze();var access=new RegistryAccess.ImmutableRegistryAccess(List.of(materials,patterns));var ops=RegistryOps.create(HashOps.CRC32C_INSTANCE,access);
  for(var v:List.of(new ArmorTrim(gold,sentry),new ArmorTrim(gold,coast),new ArmorTrim(copper,sentry))){var out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);ArmorTrim.STREAM_CODEC.encode(out,v);
   Bootstrap.realStdoutPrintln("TRIM_HASH\t"+v.material().unwrapKey().get().identifier()+"\t"+v.pattern().unwrapKey().get().identifier()+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.TRIM,v).encodeValue(ops).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(out));out.release();}
 }
}
