import net.minecraft.network.protocol.game.VecDeltaCodec;
import net.minecraft.world.phys.Vec3;
// Independent neutral local public codec witness, no server.
public final class EntityDeltaWitness {
    public static void main(String[] args) {
        VecDeltaCodec codec=new VecDeltaCodec();
        codec.setBase(new Vec3(-0.5/4096.,1.00013,2.00013));
        Vec3 first=codec.decode(1,0,-1);
        codec.setBase(first);
        Vec3 second=codec.decode(-1,1,0);
        System.out.printf(java.util.Locale.ROOT,"first %.17g %.17g %.17g%nsecond %.17g %.17g %.17g%n",first.x,first.y,first.z,second.x,second.y,second.z);
    }
}
