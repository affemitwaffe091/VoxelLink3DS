import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.PositionAndRotation;
import net.minecraft.world.phys.Vec3;
import net.minecraft.network.FriendlyByteBuf;
import net.minecraft.network.protocol.game.ServerboundMoveVehiclePacket;
import net.minecraft.network.protocol.game.ServerboundPaddleBoatPacket;
import net.minecraft.network.protocol.game.ClientboundMoveVehiclePacket;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
public final class VehiclePacketWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  var pose=PositionAndRotation.of(new Vec3(1.25,63.5,-2.75),90f,-15f);
  var out=new FriendlyByteBuf(Unpooled.buffer());ServerboundMoveVehiclePacket.STREAM_CODEC.encode(out,new ServerboundMoveVehiclePacket(pose,false));Bootstrap.realStdoutPrintln("SB_VEHICLE\t"+ByteBufUtil.hexDump(out));out.release();
  out=new FriendlyByteBuf(Unpooled.buffer());ClientboundMoveVehiclePacket.STREAM_CODEC.encode(out,new ClientboundMoveVehiclePacket(pose));Bootstrap.realStdoutPrintln("CB_VEHICLE\t"+ByteBufUtil.hexDump(out));out.release();
  for(boolean l:new boolean[]{false,true})for(boolean r:new boolean[]{false,true}){out=new FriendlyByteBuf(Unpooled.buffer());ServerboundPaddleBoatPacket.STREAM_CODEC.encode(out,new ServerboundPaddleBoatPacket(l,r));Bootstrap.realStdoutPrintln("PADDLE\t"+l+"\t"+r+"\t"+ByteBufUtil.hexDump(out));out.release();}
 }
}
