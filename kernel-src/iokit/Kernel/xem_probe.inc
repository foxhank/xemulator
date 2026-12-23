// Diagnostic IOKit provider for the QEMU research kernel, not a trust verifier.
// Publish once when the board's IOService provider is registered.
#include <IOKit/IOService.h>
#include <IOKit/IOLib.h>
#include <IOKit/IOUserClient.h>
#include <libkern/c++/OSBoolean.h>

// Generated from the board-specific firmware cache at build time.
static const unsigned char xemHashes[][20] = {
#include "xem-static-hashes.inc"
};
class XemTrustProbeClient final : public IOUserClient {
    OSDeclareDefaultStructors(XemTrustProbeClient)
public:
    IOReturn externalMethod(uint32_t selector, IOExternalMethodArguments *a,
                            IOExternalMethodDispatch *, OSObject *, void *) override {
        if (selector == 6) {
            if (!a || a->scalarInputCount != 1 || !a->scalarInput ||
                a->scalarInput[0] != 1 || a->structureInputSize != 20 ||
                !a->structureInput || a->structureInputDescriptor ||
                a->scalarOutputCount || a->structureOutputSize || a->structureOutputDescriptor)
                return kIOReturnBadArgument;
            size_t lo = 0, hi = sizeof(xemHashes) / sizeof(xemHashes[0]);
            while (lo < hi) {
                size_t mid = lo + (hi - lo) / 2;
                int cmp = memcmp(a->structureInput, xemHashes[mid], 20);
                if (!cmp) {
                    IOLog("xem: static trust cache hit\n");
                    return kIOReturnSuccess;
                }
                if (cmp < 0) hi = mid; else lo = mid + 1;
            }
            return kIOReturnNotFound;
        }
        IOLog("xem: trust probe selector=%u unsupported\n", (unsigned)selector);
        return kIOReturnUnsupported;
    }
    IOReturn clientClose() override {
        terminate();
        return kIOReturnSuccess;
    }
};
OSDefineMetaClassAndStructors(XemTrustProbeClient, IOUserClient)

class AppleMobileFileIntegrity final : public IOService {
    OSDeclareDefaultStructors(AppleMobileFileIntegrity)
public:
    IOReturn newUserClient(task_t task, void *security, UInt32 type, OSDictionary *,
                           IOUserClient **client) override {
        if (!client || !task) return kIOReturnBadArgument;
        *client = nullptr;
        if (type != 0) return kIOReturnUnsupported;
        auto *ent = IOUserClient::copyClientEntitlement(task,
            "com.apple.private.amfi.can-check-trust-cache");
        bool allowed = ent && ent == kOSBooleanTrue;
        if (ent) ent->release();
        if (!allowed) {
            IOLog("xem: trust probe entitlement missing\n");
            return kIOReturnNotPrivileged;
        }
        auto *uc = new XemTrustProbeClient;
        if (!uc) return kIOReturnNoMemory;
        if (!uc->initWithTask(task, security, type) || !uc->attach(this)) {
            uc->release();
            return kIOReturnError;
        }
        if (!uc->start(this)) {
            uc->detach(this);
            uc->release();
            return kIOReturnError;
        }
        *client = uc;
        return kIOReturnSuccess;
    }
};
OSDefineMetaClassAndStructors(AppleMobileFileIntegrity, IOService)

extern "C" bool xem_publish_amfi_probe(IOService *parent) {
    if (!parent) return false;
    auto *s = new AppleMobileFileIntegrity;
    if (!s) return false;
    if (!s->init() || !s->attach(parent)) {
        s->release();
        return false;
    }
    if (!s->start(parent)) {
        s->detach(parent);
        s->release();
        return false;
    }
    s->registerService();
    IOLog("xem: AMFI diagnostic service registered\n");
    s->release();
    return true;
}
