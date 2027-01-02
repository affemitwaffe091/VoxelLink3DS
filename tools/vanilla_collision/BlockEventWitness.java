import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import net.minecraft.network.RegistryFriendlyByteBuf;
import net.minecraft.network.protocol.game.ClientboundBlockEventPacket;
import net.minecraft.core.BlockPos;
import net.minecraft.core.RegistryAccess;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.level.block.Blocks;
import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
public class BlockEventWitness {
 public static void main(String[] args) {
    SharedConstants.tryDetectVersion(); Bootstrap.bootStrap();
    var b=new RegistryFriendlyByteBuf(Unpooled.buffer(),RegistryAccess.fromRegistryOfRegistries(BuiltInRegistries.REGISTRY));
    var packet=new ClientboundBlockEventPacket(new BlockPos(-17,-64,23),Blocks.CHEST,1,3);
    ClientboundBlockEventPacket.STREAM_CODEC.encode(b,packet);
    System.out.println("blockevent8 "+BuiltInRegistries.BLOCK.getId(Blocks.CHEST)+" "+ByteBufUtil.hexDump(b));b.release();
 }
}
