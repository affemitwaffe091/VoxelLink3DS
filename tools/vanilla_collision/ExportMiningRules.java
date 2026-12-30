import java.io.BufferedReader;
import java.io.InputStreamReader;
import net.minecraft.SharedConstants;
import net.minecraft.server.Bootstrap;
import net.minecraft.core.BlockPos;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.world.level.EmptyBlockGetter;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.state.BlockState;

// Offline, installed public API observations, not copied implementation.
public final class ExportMiningRules {
    public static void main(String[] args)throws Exception {
        SharedConstants.tryDetectVersion();Bootstrap.bootStrap();
        try(BufferedReader in=new BufferedReader(new InputStreamReader(System.in))) {
            for(String line;(line=in.readLine())!=null;) {
                int id=Integer.parseInt(line);BlockState state=Block.stateById(id);
                if(Block.getId(state)!=id)throw new IllegalArgumentException("state identity");
                String name=BuiltInRegistries.BLOCK.getKey(state.getBlock()).toString();
                System.out.println("VLCTICKS\t"+id+"\t"+name+"\t"+
                    state.getDestroySpeed(EmptyBlockGetter.INSTANCE,BlockPos.ZERO)+"\t"+state.requiresCorrectToolForDrops());
            }
        }
    }
}
