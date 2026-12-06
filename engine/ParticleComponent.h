#ifndef PARTICLE_COMPONENT_H
#define PARTICLE_COMPONENT_H

namespace ECSEngine {

struct ParticleComponent {
    // frames left before removal
    int framesLeft{};
    // frames it started with
    int totalFrames{};
};

}  // namespace ECSEngine

#endif  // PARTICLE_COMPONENT_H
