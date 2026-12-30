import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.util.List;
import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.BlockPos;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.level.EmptyBlockGetter;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.shapes.VoxelShape;

// Independent offline numeric observation using public APIs of an authorized
// local server installation. No server, no copied implementation.
public final class ExportReviewedShapes {
    static String boxes(VoxelShape s) {
        List<AABB> all=s.toAabbs();
        StringBuilder out=new StringBuilder();
        for(AABB b:all) {
            if(out.length()!=0)out.append(';');
            out.append(b.minX).append(',').append(b.minY).append(',').append(b.minZ).append(',')
               .append(b.maxX).append(',').append(b.maxY).append(',').append(b.maxZ);
        }
        return out.toString();
    }
    public static void main(String[] args)throws Exception {
        SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
        try(BufferedReader in=new BufferedReader(new InputStreamReader(System.in))) {
            for(String line;(line=in.readLine())!=null;) {
                int id=Integer.parseInt(line);BlockState s=Block.stateById(id);
                if(Block.getId(s)!=id)throw new IllegalArgumentException("state identity mismatch");
                String name=BuiltInRegistries.BLOCK.getKey(s.getBlock()).toString();
                float water=name.equals("minecraft:water")?s.getFluidState().getOwnHeight():0;
                System.out.println("VLCSTATE\t"+id+"\t"+name+"\t"+s.getBlock().getFriction()+"\t"+water+"\t"+
                    boxes(s.getCollisionShape(EmptyBlockGetter.INSTANCE,BlockPos.ZERO))+"\t"+
                    boxes(s.getShape(EmptyBlockGetter.INSTANCE,BlockPos.ZERO)));
            }
        }
    }
}
