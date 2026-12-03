#include "gpu.h"

/*
 * Redox exposes PCI devices through the userspace `pci:` scheme.
 * Enumerating device addresses is possible, but reading PCI configuration
 * space uses the scheme's privileged access operation rather than a
 * POSIX interface. Do not assume Fastfetch is running with the required
 * permissions; report no GPU until Redox provides an unprivileged
 * device-information interface.
 *
 * Keep gpu_pci.c in the build for its shared PCI ID/name resolution helpers
 * when a supported Redox enumeration path becomes available.
 */
const char* ffDetectGPUImpl(
    [[maybe_unused]] const FFGPUOptions* options,
    [[maybe_unused]] FFlist* gpus
) {
    return nullptr;
}
