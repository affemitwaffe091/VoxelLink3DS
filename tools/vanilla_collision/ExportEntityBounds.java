import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.entity.*;
import java.util.Map;
// Read-only public default dimensions and installed avatar pose table.
public final class ExportEntityBounds {
    public static void main(String[] args)throws Exception {
        SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
        for(var type:BuiltInRegistries.ENTITY_TYPE){
            var bounds=type.getDimensions();
            System.out.printf(java.util.Locale.ROOT,"VLENTITY\t%d\t%s\t%.9g\t%.9g\t%.9g\t%b%n",
              BuiltInRegistries.ENTITY_TYPE.getId(type),BuiltInRegistries.ENTITY_TYPE.getKey(type),bounds.width(),bounds.height(),bounds.eyeHeight(),bounds.fixed());
        }
        var field=Avatar.class.getDeclaredField("POSES");field.setAccessible(true);
        var map=(Map<?,?>)field.get(null);
        for(var e:map.entrySet()){
            Pose pose=(Pose)e.getKey();EntityDimensions bounds=(EntityDimensions)e.getValue();
            System.out.printf(java.util.Locale.ROOT,"VLPOSE\t%d\t%s\t%.9g\t%.9g\t%.9g%n",pose.id(),pose.getSerializedName(),bounds.width(),bounds.height(),bounds.eyeHeight());
        }
    }
}
