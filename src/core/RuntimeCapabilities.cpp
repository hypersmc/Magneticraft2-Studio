#include "RuntimeCapabilities.hpp"
#include <algorithm>

namespace studio {

const MachineCapabilities* RuntimeProfile::machine(std::string_view id) const {
    const auto it=std::find_if(machines.begin(),machines.end(),
        [id](const MachineCapabilities& m){return m.id==id;});
    return it==machines.end()?nullptr:&*it;
}

const RuntimeProfile& defaultRuntimeProfile() {
    // Audited against the renderers' AnimationFrame values and their fallback
    // requirements at the pinned mod revision (not guessed from model names).
    static const RuntimeProfile profile{
        DefaultRuntimeTarget,"1.20.1","d863ce3c9e1ad82594297daf87c04c227590920b",1,15,1,{
        {"bronze_forge_hammer",{},{},{"process"},{"workpiece","output"},
            {"running","stopped"},{"workpiece"},true,false,{}},
        {"bronze_mechanical_lathe",{"mechanical_input","spindle"},{},{},{},
            {"running","stopped","overloaded","worn"},{"input_rotor","input_output_rotor"},true,false,{}},
        {"mechanical_sifter",{"mechanical_input"},{"sifter.wear_stage"},{},{},
            {"running","stopped","overloaded","worn"},{"sieve_crank","sieve_rod","sieve_follower","sieve_carriage"},true,false,{}},
        {"primitive_grinder",{"mechanical_input"},{},{},{},
            {"running","stopped","overloaded"},{"input_axle","grinding_rotor"},true,false,{}},
        {"mechanical_ore_washer",{"trommel"},{},{},{},
            {"running","stopped","worn"},{"drum"},true,false,{}},
        {"bronze_stamp_mill",{"mechanical_input","output_shaft"},{"stamp_mill.wear_stage"},{},{},
            {"running","stopped","worn"},
            {"gearbox_frame","cross_bearing","side_lower_mount","input_coupler","input_shaft",
             "input_spindle","input_bevel","output_bevel","lower_spindle","lower_drive_shaft",
             "lower_shaft_tip","lower_pulley","upper_pulley","upper_shaft_start","upper_shaft_zero",
             "upper_shaft_middle","upper_shaft_end","upper_shaft_tip"},true,true,{}},
        {"rotary_ore_classifier",{"drum"},{"classifier.wear_stage"},{},{},
            {"running","stopped","overloaded","worn"},{"drum_rear","drum_middle","drum_front"},true,false,{}},
        {"steam_engine",{"steam_engine_output"},{},{},{},{"running","stopped","overloaded"},{},false,false,
            "Steam Engine requires native mesh preview and machine-level rig verification"},
        {"steam_engine_integrated",{"steam_engine_output","steam_engine_crank"},{},{},{},
            {"running","stopped","overloaded"},{},false,false,
            "Integrated Steam Engine requires native mesh preview and linked shaft verification"}
    }};
    return profile;
}

const RuntimeProfile* findRuntimeProfile(std::string_view id) {
    const auto& profile=defaultRuntimeProfile();
    return id==profile.id?&profile:nullptr;
}

} // namespace studio
