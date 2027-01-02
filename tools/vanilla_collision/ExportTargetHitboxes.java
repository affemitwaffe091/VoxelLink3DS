import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.entity.*;
import net.minecraft.network.syncher.EntityDataAccessor;
import java.lang.reflect.Field;
import java.util.*;
// Exact numeric dimensions and metadata accessor identities from the locally
// installed matching server. Deliberately reviewed class families only.
public final class ExportTargetHitboxes {
 static Field field(Class<?> c,String name)throws Exception {
  for(Class<?> x=c;x!=null;x=x.getSuperclass())try{var f=x.getDeclaredField(name);f.setAccessible(true);return f;}catch(NoSuchFieldException ignored){}
  throw new NoSuchFieldException(name);
 }
 static final String[] AGE={
  "cow=animal.cow.Cow","pig=animal.pig.Pig","sheep=animal.sheep.Sheep","chicken=animal.chicken.Chicken","rabbit=animal.rabbit.Rabbit","cat=animal.feline.Cat","wolf=animal.wolf.Wolf","fox=animal.fox.Fox","goat=animal.goat.Goat","horse=animal.equine.Horse","villager=npc.villager.Villager",
  "zombie=monster.zombie.Zombie","drowned=monster.zombie.Drowned","husk=monster.zombie.Husk","zombie_villager=monster.zombie.ZombieVillager","zombified_piglin=monster.zombie.ZombifiedPiglin","piglin=monster.piglin.Piglin","axolotl=animal.axolotl.Axolotl","armadillo=animal.armadillo.Armadillo","panda=animal.panda.Panda","polar_bear=animal.polarbear.PolarBear","turtle=animal.turtle.Turtle","llama=animal.equine.Llama","trader_llama=animal.equine.TraderLlama","ocelot=animal.feline.Ocelot","dolphin=animal.dolphin.Dolphin","hoglin=monster.hoglin.Hoglin","zoglin=monster.Zoglin","strider=monster.Strider","squid=animal.squid.Squid","glow_squid=animal.squid.GlowSquid"
 };
 static final String[] ADULT={"skeleton","stray","bogged","parched","wither_skeleton","creeper","spider","cave_spider","witch","pillager","vindicator","evoker","blaze","enderman","iron_golem","snow_golem","allay","bat","silverfish","endermite","ravager","vex","ghast","guardian","elder_guardian","breeze","piglin_brute","cod"};
 static final String[] ADULT_AGE={"wandering_trader=npc.wanderingtrader.WanderingTrader","bee=animal.bee.Bee","donkey=animal.equine.Donkey","mule=animal.equine.Mule","skeleton_horse=animal.equine.SkeletonHorse","zombie_horse=animal.equine.ZombieHorse","camel=animal.camel.Camel","frog=animal.frog.Frog","parrot=animal.parrot.Parrot"};
 public static void main(String[] args)throws Exception {
  SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
  Map<String,String> age=new HashMap<>();for(String r:AGE){String[] x=r.split("=");age.put(x[0],x[1]);}
  Map<String,String> adultAge=new HashMap<>();for(String r:ADULT_AGE){String[] x=r.split("=");adultAge.put(x[0],x[1]);}
  Set<String> adults=Set.of(ADULT);
  for(var t:BuiltInRegistries.ENTITY_TYPE){
   String full=BuiltInRegistries.ENTITY_TYPE.getKey(t).toString();if(!full.startsWith("minecraft:"))continue;
   String name=full.substring(10);var d=t.getDimensions();int index=-1,mode=0;boolean scaled=true;float bw=d.width(),bh=d.height();
   if(age.containsKey(name)){
    try{Class<?> c=Class.forName("net.minecraft.world.entity."+age.get(name));
     var baby=(EntityDimensions)field(c,"BABY_DIMENSIONS").get(null);var key=(EntityDataAccessor<?>)field(c,"DATA_BABY_ID").get(null);
     mode=1;index=key.id();bw=baby.width();bh=baby.height();
    }catch(ReflectiveOperationException err){Bootstrap.realStdoutPrintln("TARGET_HELD\t"+name+"\t"+err.getClass().getSimpleName());continue;}
   }else if(adultAge.containsKey(name)){
    try{Class<?> c=Class.forName("net.minecraft.world.entity."+adultAge.get(name));var key=(EntityDataAccessor<?>)field(c,"DATA_BABY_ID").get(null);index=key.id();mode=4;}
    catch(ReflectiveOperationException err){Bootstrap.realStdoutPrintln("TARGET_HELD\t"+name+"\t"+err.getClass().getSimpleName());continue;}
   }else if(name.equals("armor_stand")){
    Class<?> c=Class.forName("net.minecraft.world.entity.decoration.ArmorStand");var baby=(EntityDimensions)field(c,"BABY_DIMENSIONS").get(null);var key=(EntityDataAccessor<?>)field(c,"DATA_CLIENT_FLAGS").get(null);
    index=key.id();mode=2;bw=baby.width();bh=baby.height();
    if(c.getField("CLIENT_FLAG_SMALL").getInt(null)!=1||c.getField("CLIENT_FLAG_MARKER").getInt(null)!=16)throw new IllegalStateException("armor flag mismatch");
   }else if(name.endsWith("_boat")||name.endsWith("_raft")||name.equals("minecart")||name.endsWith("_minecart")){
    scaled=false;mode=3;
   }else if(!adults.contains(name))continue;
   Bootstrap.realStdoutPrintln("TARGET_BOUNDS\t"+BuiltInRegistries.ENTITY_TYPE.getId(t)+"\t"+full+"\t"+d.width()+"\t"+d.height()+"\t"+bw+"\t"+bh+"\t"+index+"\t"+mode+"\t"+scaled);
  }
 }
}
