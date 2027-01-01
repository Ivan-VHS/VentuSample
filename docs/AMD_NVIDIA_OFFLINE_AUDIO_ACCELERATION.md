# Offline AMD/NVIDIA neural-audio acceleration

VentuSample may admit a vendor accelerator for offline neural inference only.
The Reaper policy contract recognizes these pairings:

| Vendor | Backend | Typical user-space stack |
|---|---|---|
| NVIDIA | CUDA | CUDA Driver/Runtime, cuBLAS/cuDNN; TensorRT where a supported model plan exists |
| AMD | HIP | ROCm/HIP and MIOpen/rocBLAS where the model path supports them |
| Portable | CPU | Native C11/C++20 reference path |

The contract is deliberately not a device driver. Pytyliki owns native user-space
providers; Reaper owns provider routing; a trusted host owns memory, queues,
synchronization and device-loss recovery. The task remains on an offline worker
thread. Audio callbacks, live DAW render paths and external uploads are rejected.

An AMD descriptor must pair `amd` with `hip`; an NVIDIA descriptor must pair
`nvidia` with `cuda`. Provider presence does not prove that a given model,
quantization, plugin or ROCm/CUDA version is compatible. The worker must
advertise its supported workloads and precision modes and re-check actual
memory at dispatch time.

The policy does not bundle proprietary SDKs or weights, install drivers, set
clocks or power limits, or claim real-time safety. GPU kernels and model
adapters remain separate implementations requiring parity tests against the
CPU reference and measured output quality.
