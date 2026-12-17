#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace studio {

// A profile is a reviewed Studio contract, not a claim that every machine or
// renderer in a mod JAR is supported. IDs are immutable across releases.
inline constexpr char DefaultRuntimeTarget[] =
    "magneticraft2-forge-1.20.1@d863ce3c9e1ad82594297daf87c04c227590920b";

struct MachineCapabilities {
    std::string id;
    std::vector<std::string> angles, integers, scalars, items, states;
    std::vector<std::string> requiredComponents;
    bool animationSupported = true;
    bool genericBelts = false;
    std::string unsupportedReason;
};

struct RuntimeProfile {
    std::string id, minecraftVersion, modRevision;
    int visualFormatVersion, resourcePackFormat, nativeMeshFormat;
    std::vector<MachineCapabilities> machines;
    const MachineCapabilities* machine(std::string_view id) const;
};

const RuntimeProfile& defaultRuntimeProfile();
const RuntimeProfile* findRuntimeProfile(std::string_view id);

} // namespace studio
