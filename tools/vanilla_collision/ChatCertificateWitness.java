import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBuf;
import net.minecraft.network.protocol.game.ServerboundChatSessionUpdatePacket;
import net.minecraft.network.chat.RemoteChatSession;
import net.minecraft.world.entity.player.ProfilePublicKey;
import java.security.KeyPairGenerator;
import java.time.Instant;
import java.util.UUID;
import java.util.Arrays;
public class ChatCertificateWitness {
 public static void main(String[] args)throws Exception{
    var keys=KeyPairGenerator.getInstance("RSA");
    keys.initialize(2048);var pair=keys.generateKeyPair();
    byte[] signature={1,2,3};var uuid=new UUID(1,2);
    long expiry=1924992000123L;
    var packet=new ServerboundChatSessionUpdatePacket(new RemoteChatSession.Data(uuid,new ProfilePublicKey.Data(Instant.ofEpochMilli(expiry),pair.getPublic(),signature)));
    ByteBuf b=Unpooled.buffer();ServerboundChatSessionUpdatePacket.STREAM_CODEC.encode(b,packet);
    byte[] der=pair.getPublic().getEncoded();
    if(b.readLong()!=1||b.readLong()!=2||b.readLong()!=expiry)throw new IllegalStateException("prefix");
    int n=net.minecraft.network.VarInt.read(b);byte[] decoded=new byte[n];b.readBytes(decoded);
    if(!Arrays.equals(der,decoded)||net.minecraft.network.VarInt.read(b)!=signature.length)throw new IllegalStateException("key");
    byte[] got=new byte[signature.length];b.readBytes(got);
    if(!Arrays.equals(got,signature)||b.readableBytes()!=0)throw new IllegalStateException("signature");
    System.out.println("public codec matches UUID16+expiry64+DER vararray+signature vararray; DER bytes "+n);
    b.release();
 }
}
