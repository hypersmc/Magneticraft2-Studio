package com.magneticraft2.common.systems.GEAR;
import net.minecraft.world.phys.Vec3;
import net.minecraft.core.Direction;
import java.util.List;
/** Deliberately fails for belts: this harness must never claim to test them. */
public final class BeltPath {
    public static final double BELT_CLEARANCE=.030;
    public record Segment(double endDistance) {}
    public static List<Segment> createVisualSegments(Vec3 a,Vec3 b,Direction.Axis axis,double r,double R){
        throw new UnsupportedOperationException("BeltPath is outside this item/progress-only harness");
    }
}
