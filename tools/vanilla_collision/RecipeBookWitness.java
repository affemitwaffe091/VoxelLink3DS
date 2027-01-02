import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.*;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.core.component.DataComponents;
import net.minecraft.network.RegistryFriendlyByteBuf;
import net.minecraft.network.FriendlyByteBuf;
import net.minecraft.network.protocol.game.*;
import net.minecraft.world.item.*;
import net.minecraft.world.item.crafting.*;
import net.minecraft.world.item.crafting.display.*;
import io.netty.buffer.Unpooled;
import io.netty.buffer.ByteBufUtil;
import java.util.*;
public final class RecipeBookWitness {
 static RegistryAccess access;
 static void slot(String name,SlotDisplay v){var b=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);SlotDisplay.STREAM_CODEC.encode(b,v);Bootstrap.realStdoutPrintln("SLOT_DISPLAY\t"+name+"\t"+ByteBufUtil.hexDump(b));b.release();}
 static void recipe(String name,RecipeDisplay v){var b=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);RecipeDisplay.STREAM_CODEC.encode(b,v);Bootstrap.realStdoutPrintln("RECIPE_DISPLAY\t"+name+"\t"+ByteBufUtil.hexDump(b));b.release();}
 public static void main(String[] args){SharedConstants.tryDetectVersion();Bootstrap.bootStrap();access=RegistryAccess.fromRegistryOfRegistries(BuiltInRegistries.REGISTRY);
  var log=new SlotDisplay.ItemSlotDisplay(Items.OAK_LOG);var plank=new SlotDisplay.ItemStackSlotDisplay(new ItemStackTemplate(Items.OAK_PLANKS,4));var station=new SlotDisplay.ItemSlotDisplay(Items.CRAFTING_TABLE);
  slot("empty",SlotDisplay.Empty.INSTANCE);slot("fuel",SlotDisplay.AnyFuel.INSTANCE);slot("item",log);slot("stack",plank);
  slot("tag_direct",new SlotDisplay.TagSlotDisplay(HolderSet.direct(Items.OAK_LOG.builtInRegistryHolder(),Items.BIRCH_LOG.builtInRegistryHolder())));
  slot("with_potion",new SlotDisplay.WithAnyPotion(log));slot("only_component",new SlotDisplay.OnlyWithComponent(log,DataComponents.DAMAGE));
  slot("dyed",new SlotDisplay.DyedSlotDemo(log,plank));slot("remainder",new SlotDisplay.WithRemainder(log,plank));slot("composite",new SlotDisplay.Composite(List.of(log,plank)));
  var shaped=new ShapedCraftingRecipeDisplay(2,1,List.of(log,log),plank,station);var shapeless=new ShapelessCraftingRecipeDisplay(List.of(log),plank,station);
  recipe("shaped",shaped);recipe("shapeless",shapeless);recipe("furnace",new FurnaceRecipeDisplay(log,SlotDisplay.AnyFuel.INSTANCE,plank,new SlotDisplay.ItemSlotDisplay(Items.FURNACE),200,.35f));recipe("stonecutter",new StonecutterRecipeDisplay(log,plank,new SlotDisplay.ItemSlotDisplay(Items.STONECUTTER)));recipe("smithing",new SmithingRecipeDisplay(log,plank,log,plank,new SlotDisplay.ItemSlotDisplay(Items.SMITHING_TABLE)));
  var a=new RecipeDisplayEntry(new RecipeDisplayId(42),shapeless,OptionalInt.empty(),RecipeBookCategories.CRAFTING_BUILDING_BLOCKS,Optional.of(List.of(Ingredient.of(Items.OAK_LOG,Items.BIRCH_LOG))));
  var b=new RecipeDisplayEntry(new RecipeDisplayId(43),shaped,OptionalInt.of(7),RecipeBookCategories.CRAFTING_MISC,Optional.empty());
  var out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);ClientboundRecipeBookAddPacket.STREAM_CODEC.encode(out,new ClientboundRecipeBookAddPacket(List.of(new ClientboundRecipeBookAddPacket.Entry(a,true,true),new ClientboundRecipeBookAddPacket.Entry(b,false,false)),true));Bootstrap.realStdoutPrintln("BOOK_ADD\t"+ByteBufUtil.hexDump(out));out.release();
  out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);RecipeDisplayEntry.STREAM_CODEC.encode(out,a);Bootstrap.realStdoutPrintln("ENTRY_A\t"+ByteBufUtil.hexDump(out));out.release();
  out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);RecipeDisplayEntry.STREAM_CODEC.encode(out,b);Bootstrap.realStdoutPrintln("ENTRY_B\t"+ByteBufUtil.hexDump(out));out.release();
  var plain=new FriendlyByteBuf(Unpooled.buffer());ServerboundPlaceRecipePacket.STREAM_CODEC.encode(plain,new ServerboundPlaceRecipePacket(7,new RecipeDisplayId(42),true));Bootstrap.realStdoutPrintln("PLACE_RECIPE\t"+ByteBufUtil.hexDump(plain));plain.release();
  out=new RegistryFriendlyByteBuf(Unpooled.buffer(),access);ClientboundPlaceGhostRecipePacket.STREAM_CODEC.encode(out,new ClientboundPlaceGhostRecipePacket(7,shapeless));Bootstrap.realStdoutPrintln("GHOST_RECIPE\t"+ByteBufUtil.hexDump(out));out.release();
  var bytes=Unpooled.buffer();ClientboundRecipeBookRemovePacket.STREAM_CODEC.encode(bytes,new ClientboundRecipeBookRemovePacket(List.of(new RecipeDisplayId(42),new RecipeDisplayId(43))));Bootstrap.realStdoutPrintln("REMOVE_RECIPE\t"+ByteBufUtil.hexDump(bytes));bytes.release();
 }
}
