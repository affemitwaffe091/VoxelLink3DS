import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.RegistryAccess;
import net.minecraft.core.Holder;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.network.RegistryFriendlyByteBuf;
import net.minecraft.network.protocol.game.ServerboundSetBeaconPacket;
import net.minecraft.world.level.block.entity.BeaconBlockEntity;
import net.minecraft.world.inventory.BeaconMenu;
import net.minecraft.world.effect.MobEffects;
import net.minecraft.world.effect.MobEffect;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import java.util.*;
public final class BeaconWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  var access=RegistryAccess.fromRegistryOfRegistries(BuiltInRegistries.REGISTRY);
  List<Holder<MobEffect>> effects=List.of(MobEffects.SPEED,MobEffects.HASTE,MobEffects.RESISTANCE,MobEffects.JUMP_BOOST,MobEffects.STRENGTH,MobEffects.REGENERATION);
  for(int level=0;level<=4;++level)for(var a:effects){for(int j=-1;j<effects.size();++j){var b=j<0?null:effects.get(j);
   if(!BeaconBlockEntity.validateEffects(a,b,level))continue;
   Bootstrap.realStdoutPrintln("BEACON_VALID\t"+level+"\t"+(BeaconMenu.encodeEffect(a)-1)+"\t"+(BeaconMenu.encodeEffect(b)-1));
  }}
  for(var a:effects){var b=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);ServerboundSetBeaconPacket.STREAM_CODEC.encode(b,new ServerboundSetBeaconPacket(Optional.of(a),Optional.of(MobEffects.REGENERATION)));Bootstrap.realStdoutPrintln("BEACON_PACKET\t"+(BeaconMenu.encodeEffect(a)-1)+"\t9\t"+ByteBufUtil.hexDump(b));b.release();}
  var b=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);ServerboundSetBeaconPacket.STREAM_CODEC.encode(b,new ServerboundSetBeaconPacket(Optional.of(MobEffects.SPEED),Optional.empty()));Bootstrap.realStdoutPrintln("BEACON_PACKET\t0\t-1\t"+ByteBufUtil.hexDump(b));b.release();
 }
}
