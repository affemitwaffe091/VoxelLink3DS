import net.minecraft.core.Holder;
import net.minecraft.resources.Identifier;
import net.minecraft.world.entity.ai.attributes.*;
public class AttributeWitness {
  public static void main(String[] args) {
    net.minecraft.SharedConstants.tryDetectVersion();net.minecraft.server.Bootstrap.bootStrap();
    var a = new AttributeInstance(Holder.direct(new RangedAttribute("neutral", 2, 0, 100)), x->{});
    a.setBaseValue(2);
    a.addTransientModifier(new AttributeModifier(Identifier.parse("neutral:a"), 1, AttributeModifier.Operation.ADD_VALUE));
    a.addTransientModifier(new AttributeModifier(Identifier.parse("neutral:b"), .5, AttributeModifier.Operation.ADD_MULTIPLIED_BASE));
    a.addTransientModifier(new AttributeModifier(Identifier.parse("neutral:c"), .25, AttributeModifier.Operation.ADD_MULTIPLIED_TOTAL));
    System.out.println("VALUE " + a.getValue());
  }
}
