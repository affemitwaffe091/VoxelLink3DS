import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.*;
import net.minecraft.core.component.*;
import net.minecraft.core.registries.Registries;
import net.minecraft.resources.*;
import net.minecraft.util.HashOps;
import net.minecraft.world.item.component.UseCooldown;
import net.minecraft.world.item.alchemy.*;
import net.minecraft.network.RegistryFriendlyByteBuf;
import com.mojang.serialization.Lifecycle;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import java.util.*;
public final class CooldownPotionWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  var reg=new MappedRegistry<Potion>(Registries.POTION,Lifecycle.stable());
  var swiftness=reg.register(ResourceKey.create(Registries.POTION,Identifier.parse("minecraft:swiftness")),new Potion("qa_neutral"),RegistrationInfo.BUILT_IN);
  reg.freeze();var access=new RegistryAccess.ImmutableRegistryAccess(List.of(reg));var ops=RegistryOps.create(HashOps.CRC32C_INSTANCE,access);
  int i=0;for(var v:List.of(new UseCooldown(.5f),new UseCooldown(1.25f,Optional.of(Identifier.parse("minecraft:ender_pearl"))),new UseCooldown(2.0f,Optional.of(Identifier.parse("qa:neutral"))))){var out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);UseCooldown.STREAM_CODEC.encode(out,v);Bootstrap.realStdoutPrintln("COOLDOWN\t"+(i++)+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.USE_COOLDOWN,v).encodeValue(ops).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(out));out.release();}
  i=0;for(var v:List.of(new PotionContents(swiftness),new PotionContents(Optional.of(swiftness),Optional.of(0x123456),List.of(),Optional.empty()),new PotionContents(Optional.empty(),Optional.of(0xabcdef),List.of(),Optional.empty()),PotionContents.EMPTY)){var out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);PotionContents.STREAM_CODEC.encode(out,v);Bootstrap.realStdoutPrintln("POTION_COLOR\t"+(i++)+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.POTION_CONTENTS,v).encodeValue(ops).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(out));out.release();}
 }
}
