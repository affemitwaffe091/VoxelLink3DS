import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.component.*;
import net.minecraft.util.HashOps;
import net.minecraft.world.item.component.UseEffects;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import java.util.*;
public final class UseEffectsWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();int i=0;
  for(var v:List.of(UseEffects.DEFAULT,new UseEffects(true,false,1f),new UseEffects(true,true,.5f),new UseEffects(false,false,0f))){var out=Unpooled.buffer();UseEffects.STREAM_CODEC.encode(out,v);Bootstrap.realStdoutPrintln("USE_EFFECTS\t"+(i++)+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.USE_EFFECTS,v).encodeValue(HashOps.CRC32C_INSTANCE).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(out));out.release();}
 }
}
