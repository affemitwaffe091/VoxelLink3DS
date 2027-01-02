import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.component.*;
import net.minecraft.util.HashOps;
import net.minecraft.world.level.saveddata.maps.MapId;
import net.minecraft.world.item.component.MapPostProcessing;
import net.minecraft.world.item.component.DyedItemColor;
import net.minecraft.world.item.DyeColor;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
public final class MapComponentWitness {
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  for(int id:new int[]{0,1,42,65535,2147483647}){
   var m=new MapId(id);var b=Unpooled.buffer();MapId.STREAM_CODEC.encode(b,m);
   Bootstrap.realStdoutPrintln("MAP_ID\t"+id+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.MAP_ID,m).encodeValue(HashOps.CRC32C_INSTANCE).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(b));b.release();
  }
  for(var v:MapPostProcessing.values()){
   var b=Unpooled.buffer();MapPostProcessing.STREAM_CODEC.encode(b,v);
   try{var hash=new TypedDataComponent<>(DataComponents.MAP_POST_PROCESSING,v).encodeValue(HashOps.CRC32C_INSTANCE);Bootstrap.realStdoutPrintln("MAP_POST\t"+v+"\t"+v.id()+"\t"+hash+"\t"+ByteBufUtil.hexDump(b));}catch(RuntimeException e){Bootstrap.realStdoutPrintln("MAP_POST_HELD\t"+v+"\t"+v.id()+"\t"+ByteBufUtil.hexDump(b)+"\t"+e.getClass().getName());}b.release();
  }
  for(int rgb:new int[]{0,1,0x123456,0xff0000,0x00ff00,0x0000ff,0xffffff}){
   var v=new DyedItemColor(rgb);var b=Unpooled.buffer();DyedItemColor.STREAM_CODEC.encode(b,v);
   Bootstrap.realStdoutPrintln("DYED_RGB\t"+Integer.toUnsignedString(rgb,16)+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.DYED_COLOR,v).encodeValue(HashOps.CRC32C_INSTANCE).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(b));b.release();
  }
  for(var c:DyeColor.values()){
   var b=Unpooled.buffer();DyeColor.STREAM_CODEC.encode(b,c);
   Bootstrap.realStdoutPrintln("DYE\t"+c.getId()+"\t"+c.getName()+"\t"+Integer.toUnsignedString(new TypedDataComponent<>(DataComponents.BASE_COLOR,c).encodeValue(HashOps.CRC32C_INSTANCE).getOrThrow().asInt(),16)+"\t"+ByteBufUtil.hexDump(b));b.release();
  }
 }
}
