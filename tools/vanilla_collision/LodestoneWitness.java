import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.*;
import net.minecraft.core.component.*;
import net.minecraft.util.HashOps;
import net.minecraft.world.item.component.LodestoneTracker;
import net.minecraft.world.level.Level;
import net.minecraft.network.RegistryFriendlyByteBuf;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import java.util.*;
public final class LodestoneWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  var access=RegistryAccess.EMPTY;var ops=HashOps.CRC32C_INSTANCE;
  var p=new BlockPos(12,-54,-21);var a=GlobalPos.of(Level.OVERWORLD,p);var b=GlobalPos.of(Level.NETHER,new BlockPos(-1024,64,2048));
  Bootstrap.realStdoutPrintln("POS\t"+Integer.toUnsignedString(BlockPos.CODEC.encodeStart(ops,p).getOrThrow().asInt(),16)+"\t"+Integer.toUnsignedString(GlobalPos.CODEC.encodeStart(ops,a).getOrThrow().asInt(),16)+"\t"+Integer.toUnsignedString(ops.createBoolean(false).asInt(),16));
  int i=0;for(var v:List.of(new LodestoneTracker(Optional.empty(),true),new LodestoneTracker(Optional.empty(),false),new LodestoneTracker(Optional.of(a),true),new LodestoneTracker(Optional.of(a),false),new LodestoneTracker(Optional.of(b),true))){var out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);LodestoneTracker.STREAM_CODEC.encode(out,v);Bootstrap.realStdoutPrintln("LODESTONE\t"+(i++)+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.LODESTONE_TRACKER,v).encodeValue(ops).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(out));out.release();}
 }
}
