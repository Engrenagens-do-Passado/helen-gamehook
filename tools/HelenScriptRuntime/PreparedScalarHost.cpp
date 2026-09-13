#include "PreparedScalarHost.h"
#include "PreparedWorkerLauncher.h"
#include "LocalCapabilityPipe.h"
#include <stdexcept>
#include <string>

namespace helen::script {
double PreparedScalarHost::Evaluate(const PinnedWorkerImage& image, PSID container, std::span<const std::byte> source, double input) {
    sandbox::LocalCapabilityPipe pipe(container);
    sandbox::WorkerProcess worker = PreparedWorkerLauncher::Launch(image, container,
        L"scalar|" + std::to_wstring(GetCurrentProcessId()) + L"|" + pipe.GetName());
    try {
        worker.Resume();
        const double proposal = pipe.ServeScalar(worker, container, source, input);
        if (worker.Wait(5000) != 0) { throw std::runtime_error("Scalar worker did not exit successfully"); }
        return proposal;
    } catch (...) {
        worker.Terminate();
        (void)worker.Wait(5000);
        throw;
    }
}
}
