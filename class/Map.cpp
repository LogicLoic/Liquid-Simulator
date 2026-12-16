#include "Map.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
struct CudaPixel {
    float amount;
    float directionX;
    float directionY;
    float direction;
    std::uint32_t color;
    std::uint32_t flags;
};

std::uint32_t PackColor(sf::Color color) {
    return (static_cast<std::uint32_t>(color.r) << 24) |
        (static_cast<std::uint32_t>(color.g) << 16) |
        (static_cast<std::uint32_t>(color.b) << 8) |
        static_cast<std::uint32_t>(color.a);
}

sf::Color UnpackColor(std::uint32_t color) {
    return sf::Color(
        static_cast<std::uint8_t>(color >> 24),
        static_cast<std::uint8_t>(color >> 16),
        static_cast<std::uint8_t>(color >> 8),
        static_cast<std::uint8_t>(color));
}

#ifdef _WIN32
using CudaResult = int;
using CudaDevice = int;
using CudaDevicePtr = unsigned long long;
using CudaContext = void*;
using CudaModule = void*;
using CudaFunction = void*;
using NvrtcProgram = void*;

class CudaBackend {
public:
    ~CudaBackend() {
        Release();
    }

    bool Update(std::vector<std::vector<Pixel>>& current,
        std::vector<std::vector<Pixel>>& next, int width, int height,
        double directionalBlend, unsigned int steps, bool uploadState,
        const void* owner) {
        if (failed || !Initialize(width, height))
            return false;

        const std::size_t count = static_cast<std::size_t>(width) * height;
        const bool needsUpload =
            uploadState || currentOwner != owner || currentStateDevice == 0;
        CudaDevicePtr currentDevice = needsUpload ? deviceInput : currentStateDevice;
        CudaDevicePtr nextDevice =
            currentDevice == deviceInput ? deviceOutput : deviceInput;
        CudaResult result = 0;
        if (needsUpload) {
            std::size_t index = 0;
            for (const auto& row : current) {
                for (const Pixel& pixel : row) {
                    hostInput[index++] = {
                        static_cast<float>(pixel.GetAmount()),
                        static_cast<float>(pixel.GetDirectionX()),
                        static_cast<float>(pixel.GetDirectionY()),
                        static_cast<float>(pixel.GetDirection()),
                        PackColor(pixel.GetColor()),
                        (pixel.isWall() ? 1u : 0u) |
                            (pixel.HasDirection() ? 2u : 0u)
                    };
                }
            }
            result = copyHostToDevice(
                currentDevice, hostInput.data(), count * sizeof(CudaPixel));
            if (result != 0)
                return Disable("copying simulation state to the GPU", result);
        }

        int kernelWidth = width;
        int kernelHeight = height;
        float strength = 0.75f * static_cast<float>(
            std::clamp(directionalBlend, 0.0, 1.0));
        const unsigned int blockSize = 256;
        const unsigned int gridSize = static_cast<unsigned int>(
            (count + blockSize - 1) / blockSize);
        for (unsigned int step = 0; step < steps; ++step) {
            void* weightArguments[] = {
                &currentDevice, &deviceExpansionShares, &kernelWidth,
                &kernelHeight, &strength
            };
            result = launchKernel(expansionKernel, gridSize, 1, 1, blockSize, 1, 1,
                0, nullptr, weightArguments, nullptr);
            if (result != 0)
                return Disable("calculating liquid expansion shares", result);

            void* arguments[] = {
                &currentDevice, &nextDevice, &deviceExpansionShares, &kernelWidth,
                &kernelHeight
            };
            result = launchKernel(kernel, gridSize, 1, 1, blockSize, 1, 1,
                0, nullptr, arguments, nullptr);
            if (result != 0)
                return Disable("launching the simulation kernel", result);
            std::swap(currentDevice, nextDevice);
        }
        result = synchronizeContext();
        if (result != 0)
            return Disable("waiting for the simulation kernel", result);
        result = copyDeviceToHost(
            hostOutput.data(), currentDevice, count * sizeof(CudaPixel));
        if (result != 0)
            return Disable("copying simulation state from the GPU", result);
        currentStateDevice = currentDevice;
        currentOwner = owner;

        std::size_t index = 0;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const CudaPixel& state = hostOutput[index++];
                Pixel& pixel = next[y][x];
                pixel.SetColor(UnpackColor(state.color));
                if ((state.flags & 1u) != 0) {
                    pixel.SetWall(true);
                    pixel.SetColor(sf::Color(110, 110, 110));
                    continue;
                }

                pixel.SetWall(false);
                pixel.SetAmount(state.amount);
                if ((state.flags & 2u) != 0) {
                    pixel.SetDirectionComponents(
                        state.direction, state.directionX, state.directionY);
                } else {
                    pixel.ClearDirection();
                }
            }
        }
        return true;
    }

private:
    using InitFn = CudaResult(__stdcall*)(unsigned int);
    using DeviceGetFn = CudaResult(__stdcall*)(CudaDevice*, int);
    using ContextCreateFn = CudaResult(__stdcall*)(CudaContext*, unsigned int, CudaDevice);
    using ContextDestroyFn = CudaResult(__stdcall*)(CudaContext);
    using ModuleLoadFn = CudaResult(__stdcall*)(CudaModule*, const void*);
    using ModuleUnloadFn = CudaResult(__stdcall*)(CudaModule);
    using ModuleGetFunctionFn = CudaResult(__stdcall*)(CudaFunction*, CudaModule, const char*);
    using MemAllocFn = CudaResult(__stdcall*)(CudaDevicePtr*, std::size_t);
    using MemFreeFn = CudaResult(__stdcall*)(CudaDevicePtr);
    using CopyHostToDeviceFn = CudaResult(__stdcall*)(CudaDevicePtr, const void*, std::size_t);
    using CopyDeviceToHostFn = CudaResult(__stdcall*)(void*, CudaDevicePtr, std::size_t);
    using LaunchKernelFn = CudaResult(__stdcall*)(CudaFunction, unsigned int, unsigned int,
        unsigned int, unsigned int, unsigned int, unsigned int, unsigned int,
        void*, void**, void**);
    using SynchronizeFn = CudaResult(__stdcall*)();
    using NvrtcCreateProgramFn = CudaResult(__stdcall*)(NvrtcProgram*, const char*,
        const char*, int, const char* const*, const char* const*);
    using NvrtcCompileProgramFn = CudaResult(__stdcall*)(NvrtcProgram, int,
        const char* const*);
    using NvrtcGetPTXSizeFn = CudaResult(__stdcall*)(NvrtcProgram, std::size_t*);
    using NvrtcGetPTXFn = CudaResult(__stdcall*)(NvrtcProgram, char*);
    using NvrtcGetProgramLogSizeFn = CudaResult(__stdcall*)(NvrtcProgram, std::size_t*);
    using NvrtcGetProgramLogFn = CudaResult(__stdcall*)(NvrtcProgram, char*);
    using NvrtcDestroyProgramFn = CudaResult(__stdcall*)(NvrtcProgram*);

    bool Initialize(int width, int height) {
        if (initialized)
            return width == gridWidth && height == gridHeight;

        initialized = true;
        gridWidth = width;
        gridHeight = height;
        library = LoadLibraryA("nvcuda.dll");
        if (!library)
            return Disable("loading the NVIDIA driver", static_cast<int>(GetLastError()));

        if (!LoadFunction(init, "cuInit") ||
            !LoadFunction(deviceGet, "cuDeviceGet") ||
            !LoadFunction(contextCreate, "cuCtxCreate_v2") ||
            !LoadFunction(contextDestroy, "cuCtxDestroy_v2") ||
            !LoadFunction(moduleLoad, "cuModuleLoadData") ||
            !LoadFunction(moduleUnload, "cuModuleUnload") ||
            !LoadFunction(moduleGetFunction, "cuModuleGetFunction") ||
            !LoadFunction(memAlloc, "cuMemAlloc_v2") ||
            !LoadFunction(memFree, "cuMemFree_v2") ||
            !LoadFunction(copyHostToDevice, "cuMemcpyHtoD_v2") ||
            !LoadFunction(copyDeviceToHost, "cuMemcpyDtoH_v2") ||
            !LoadFunction(launchKernel, "cuLaunchKernel") ||
            !LoadFunction(synchronizeContext, "cuCtxSynchronize")) {
            return Disable("loading a required CUDA driver function", 0);
        }

        CudaResult result = init(0);
        if (result != 0)
            return Disable("initializing the CUDA driver", result);
        CudaDevice device = 0;
        result = deviceGet(&device, 0);
        if (result != 0)
            return Disable("selecting the CUDA device", result);
        result = contextCreate(&context, 0, device);
        if (result != 0)
            return Disable("creating the CUDA context", result);

        if (!LoadNvrtc())
            return Disable("loading the CUDA runtime compiler", 0);
        std::ifstream sourceFile(GetKernelSourcePath(), std::ios::binary);
        if (!sourceFile)
            return Disable("opening MapCuda.cu", 0);
        const std::string source((std::istreambuf_iterator<char>(sourceFile)),
            std::istreambuf_iterator<char>());
        NvrtcProgram program = nullptr;
        result = nvrtcCreateProgram(&program, source.c_str(), "MapCuda.cu",
            0, nullptr, nullptr);
        if (result != 0)
            return Disable("creating the CUDA kernel program", result);
        const char* options[] = {"--gpu-architecture=compute_75", "--std=c++14"};
        result = nvrtcCompileProgram(program, 2, options);
        if (result != 0) {
            std::size_t logSize = 0;
            nvrtcGetProgramLogSize(program, &logSize);
            std::string log(logSize, '\0');
            if (logSize > 0)
                nvrtcGetProgramLog(program, &log[0]);
            nvrtcDestroyProgram(&program);
            return Disable(std::string("compiling the CUDA kernel: ") + log, result);
        }
        std::size_t ptxSize = 0;
        result = nvrtcGetPTXSize(program, &ptxSize);
        if (result != 0) {
            nvrtcDestroyProgram(&program);
            return Disable("getting compiled CUDA kernel size", result);
        }
        std::string ptx(ptxSize, '\0');
        result = nvrtcGetPTX(program, &ptx[0]);
        nvrtcDestroyProgram(&program);
        if (result != 0)
            return Disable("getting compiled CUDA kernel code", result);
        ReleaseNvrtc();
        result = moduleLoad(&module, ptx.data());
        if (result != 0)
            return Disable("loading the CUDA simulation kernel", result);
        result = moduleGetFunction(&kernel, module, "UpdateKernel");
        if (result != 0)
            return Disable("finding the CUDA simulation kernel", result);
        result = moduleGetFunction(
            &expansionKernel, module, "ComputeExpansionShares");
        if (result != 0)
            return Disable("finding the CUDA flow calculation kernel", result);

        const std::size_t bytes =
            static_cast<std::size_t>(width) * height * sizeof(CudaPixel);
        result = memAlloc(&deviceInput, bytes);
        if (result != 0)
            return Disable("allocating GPU input memory", result);
        result = memAlloc(&deviceOutput, bytes);
        if (result != 0)
            return Disable("allocating GPU output memory", result);
        result = memAlloc(&deviceExpansionShares,
            static_cast<std::size_t>(width) * height * 9 * sizeof(float));
        if (result != 0)
            return Disable("allocating GPU expansion memory", result);
        hostInput.resize(static_cast<std::size_t>(width) * height);
        hostOutput.resize(static_cast<std::size_t>(width) * height);
        return true;
    }

    bool LoadNvrtc() {
        std::vector<std::string> toolkitRoots;
        char pathBuffer[32768] = {};
        DWORD length = GetEnvironmentVariableA(
            "CUDA_PATH", pathBuffer, static_cast<DWORD>(sizeof(pathBuffer)));
        if (length > 0 && length < sizeof(pathBuffer))
            toolkitRoots.emplace_back(pathBuffer, length);

        length = GetEnvironmentVariableA(
            "ProgramFiles", pathBuffer, static_cast<DWORD>(sizeof(pathBuffer)));
        if (length == 0 || length >= sizeof(pathBuffer))
            return false;
        const std::string searchPattern =
            std::string(pathBuffer, length) +
            "\\NVIDIA GPU Computing Toolkit\\CUDA\\v*";
        WIN32_FIND_DATAA directoryData = {};
        HANDLE search = FindFirstFileA(searchPattern.c_str(), &directoryData);
        if (search != INVALID_HANDLE_VALUE) {
            do {
                if ((directoryData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 &&
                    directoryData.cFileName[0] != '.') {
                    toolkitRoots.push_back(
                        std::string(pathBuffer, length) +
                        "\\NVIDIA GPU Computing Toolkit\\CUDA\\" +
                        directoryData.cFileName);
                }
            } while (FindNextFileA(search, &directoryData));
            FindClose(search);
        }
        std::sort(toolkitRoots.begin(), toolkitRoots.end(), std::greater<std::string>());

        WIN32_FIND_DATAA libraryData = {};
        for (const std::string& root : toolkitRoots) {
            const std::string libraryPattern =
                root + "\\bin\\x64\\nvrtc64_*.dll";
            search = FindFirstFileA(libraryPattern.c_str(), &libraryData);
            if (search == INVALID_HANDLE_VALUE)
                continue;
            const std::string nvrtcPath =
                root + "\\bin\\x64\\" + libraryData.cFileName;
            FindClose(search);
            const std::string nvrtcDirectory = root + "\\bin\\x64";
            if (!SetDllDirectoryA(nvrtcDirectory.c_str()))
                continue;
            dllDirectoryAdjusted = true;
            nvrtcLibrary = LoadLibraryExA(
                nvrtcPath.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
            if (nvrtcLibrary)
                break;
        }
        if (!nvrtcLibrary)
            return false;

        return LoadNvrtcFunction(nvrtcCreateProgram, "nvrtcCreateProgram") &&
            LoadNvrtcFunction(nvrtcCompileProgram, "nvrtcCompileProgram") &&
            LoadNvrtcFunction(nvrtcGetPTXSize, "nvrtcGetPTXSize") &&
            LoadNvrtcFunction(nvrtcGetPTX, "nvrtcGetPTX") &&
            LoadNvrtcFunction(nvrtcGetProgramLogSize, "nvrtcGetProgramLogSize") &&
            LoadNvrtcFunction(nvrtcGetProgramLog, "nvrtcGetProgramLog") &&
            LoadNvrtcFunction(nvrtcDestroyProgram, "nvrtcDestroyProgram");
    }

    template <typename Function>
    bool LoadFunction(Function& function, const char* name) {
        function = reinterpret_cast<Function>(GetProcAddress(library, name));
        return function != nullptr;
    }

    template <typename Function>
    bool LoadNvrtcFunction(Function& function, const char* name) {
        function = reinterpret_cast<Function>(GetProcAddress(nvrtcLibrary, name));
        return function != nullptr;
    }

    std::string GetKernelSourcePath() const {
        std::string path(32768, '\0');
        const DWORD length = GetModuleFileNameA(nullptr, &path[0],
            static_cast<DWORD>(path.size()));
        if (length == 0 || length >= path.size())
            return "MapCuda.cu";
        path.resize(length);
        const std::size_t separator = path.find_last_of("\\/");
        const std::string executableDirectory =
            separator == std::string::npos ? "" : path.substr(0, separator + 1);
        std::ifstream packagedSource(executableDirectory + "MapCuda.cu",
            std::ios::binary);
        if (packagedSource)
            return executableDirectory + "MapCuda.cu";
        return executableDirectory + "class\\MapCuda.cu";
    }

    bool Disable(const std::string& operation, int error) {
        failed = true;
        const std::string message = std::string(
            "Liquid Simulator CUDA backend disabled while ") + operation +
            " (error " + std::to_string(error) + "). Falling back to CPU.\n";
        OutputDebugStringA(message.c_str());
        Release();
        return false;
    }

    void ReleaseNvrtc() {
        if (nvrtcLibrary)
            FreeLibrary(nvrtcLibrary);
        nvrtcLibrary = nullptr;
        if (dllDirectoryAdjusted) {
            SetDllDirectoryA(nullptr);
            dllDirectoryAdjusted = false;
        }
    }

    void Release() {
        if (deviceExpansionShares != 0 && memFree)
            memFree(deviceExpansionShares);
        if (deviceOutput != 0 && memFree)
            memFree(deviceOutput);
        if (deviceInput != 0 && memFree)
            memFree(deviceInput);
        deviceOutput = 0;
        deviceInput = 0;
        deviceExpansionShares = 0;
        if (module && moduleUnload)
            moduleUnload(module);
        module = nullptr;
        if (context && contextDestroy)
            contextDestroy(context);
        context = nullptr;
        if (library)
            FreeLibrary(library);
        library = nullptr;
        ReleaseNvrtc();
    }

    HMODULE library = nullptr;
    HMODULE nvrtcLibrary = nullptr;
    bool dllDirectoryAdjusted = false;
    CudaContext context = nullptr;
    CudaModule module = nullptr;
    CudaFunction kernel = nullptr;
    CudaFunction expansionKernel = nullptr;
    CudaDevicePtr deviceInput = 0;
    CudaDevicePtr deviceOutput = 0;
    CudaDevicePtr deviceExpansionShares = 0;
    CudaDevicePtr currentStateDevice = 0;
    const void* currentOwner = nullptr;
    int gridWidth = 0;
    int gridHeight = 0;
    bool initialized = false;
    bool failed = false;
    std::vector<CudaPixel> hostInput;
    std::vector<CudaPixel> hostOutput;

    InitFn init = nullptr;
    DeviceGetFn deviceGet = nullptr;
    ContextCreateFn contextCreate = nullptr;
    ContextDestroyFn contextDestroy = nullptr;
    ModuleLoadFn moduleLoad = nullptr;
    ModuleUnloadFn moduleUnload = nullptr;
    ModuleGetFunctionFn moduleGetFunction = nullptr;
    MemAllocFn memAlloc = nullptr;
    MemFreeFn memFree = nullptr;
    CopyHostToDeviceFn copyHostToDevice = nullptr;
    CopyDeviceToHostFn copyDeviceToHost = nullptr;
    LaunchKernelFn launchKernel = nullptr;
    SynchronizeFn synchronizeContext = nullptr;
    NvrtcCreateProgramFn nvrtcCreateProgram = nullptr;
    NvrtcCompileProgramFn nvrtcCompileProgram = nullptr;
    NvrtcGetPTXSizeFn nvrtcGetPTXSize = nullptr;
    NvrtcGetPTXFn nvrtcGetPTX = nullptr;
    NvrtcGetProgramLogSizeFn nvrtcGetProgramLogSize = nullptr;
    NvrtcGetProgramLogFn nvrtcGetProgramLog = nullptr;
    NvrtcDestroyProgramFn nvrtcDestroyProgram = nullptr;
};

CudaBackend cudaBackend;
#endif
}

Map::Map(int width, int height)
:
width(width),
height(height)
{
    pixels.resize(height);
    pixels_next.resize(height);
    for (int i = 0; i < height; i++) {
        pixels[i].resize(width);
        pixels_next[i].resize(width);
    }
}


Map::~Map() {}


void Map::Update(double directionalBlend, unsigned int steps) {
    if (steps == 0)
        return;
    const int width = this->width;
    const int height = this->height;

#ifdef _WIN32
    usingCuda = cudaBackend.Update(
        pixels, pixels_next, width, height, directionalBlend, steps,
        gpuStateDirty, this);
    if (usingCuda) {
        pixels.swap(pixels_next);
        gpuStateDirty = false;
        return;
    }
#else
    usingCuda = false;
#endif

    static constexpr int dx[9] = {-1, 0, 1, -1, 0, 1, -1, 0, 1};
    static constexpr int dy[9] = {-1, -1, -1, 0, 0, 0, 1, 1, 1};
    const float directionalStrength = 0.75f * static_cast<float>(
        std::clamp(directionalBlend, 0.0, 1.0));

    for (unsigned int step = 0; step < steps; ++step) {
    #pragma omp parallel for schedule(static)
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            Pixel& source = pixels[y][x];
            if (source.isWall()) {
                source.SetNeighborCount(0);
                source.ExpandCalculate();
                continue;
            }

            std::array<double, 9> neighborWeights = {};
            int neighborCount = 0;
            for (int i = 0; i < 9; i++) {
                if (i == 4)
                    continue;
                const int nx = x + dx[i];
                const int ny = y + dy[i];
                if (nx < 0 || nx >= width || ny < 0 || ny >= height ||
                    pixels[ny][nx].isWall())
                    continue;
                if (dx[i] != 0 && dy[i] != 0 &&
                    (pixels[y][nx].isWall() || pixels[ny][x].isWall()))
                    continue;

                const float alignment =
                    (dx[i] * static_cast<float>(source.GetDirectionX()) +
                        dy[i] * static_cast<float>(source.GetDirectionY())) /
                    (dx[i] != 0 && dy[i] != 0 ? 1.41421356237f : 1.0f);
                neighborWeights[i] = 1.0f + directionalStrength * alignment;
                ++neighborCount;
            }
            source.SetNeighborCount(neighborCount);
            source.ExpandCalculate(neighborWeights);
        }
    }

    #pragma omp parallel for schedule(static)
    for (int y = 0; y < height; y++) {
        auto& nextRow = pixels_next[y];
        for (int x = 0; x < width; x++) {
            if (pixels[y][x].isWall()) {
                nextRow[x].SetWall(true);
                nextRow[x].SetColor(sf::Color(110, 110, 110));
                continue;
            }

            sf::Color liquidColors[9];
            float liquidAmounts[9] = {};
            float liquidDirectionX[9] = {};
            float liquidDirectionY[9] = {};
            float liquidDirectionMagnitude[9] = {};
            int liquidCount = 0;

            const int firstSourceY = y > 0 ? y - 1 : 0;
            const int lastSourceY = y + 1 < height ? y + 1 : height - 1;
            const int firstSourceX = x > 0 ? x - 1 : 0;
            const int lastSourceX = x + 1 < width ? x + 1 : width - 1;

            for (int sourceY = firstSourceY; sourceY <= lastSourceY; sourceY++) {
                const auto& sourceRow = pixels[sourceY];
                for (int sourceX = firstSourceX; sourceX <= lastSourceX; sourceX++) {
                    const Pixel& source = sourceRow[sourceX];
                    if (source.isWall())
                        continue;
                    if (sourceX != x && sourceY != y &&
                        (pixels[sourceY][x].isWall() || pixels[y][sourceX].isWall()))
                        continue;
                    const int expansionIndex =
                        (y - sourceY + 1) * 3 + (x - sourceX + 1);
                    const double amount = source.Expand()[expansionIndex];
                    if (amount <= 0.0)
                        continue;

                    const sf::Color sourceColor = source.GetColor();
                    float flowX = 0.0f;
                    float flowY = 0.0f;

                    if (sourceX == x && sourceY == y) {
                        flowX = static_cast<float>(amount * source.GetDirectionX());
                        flowY = static_cast<float>(amount * source.GetDirectionY());
                    } else {
                        const int offsetX = x - sourceX;
                        const int offsetY = y - sourceY;
                        const float directionX = static_cast<float>(offsetX);
                        const float directionY = static_cast<float>(offsetY);
                        const float directionLength = std::sqrt(
                            directionX * directionX + directionY * directionY);
                        flowX = static_cast<float>(amount * directionX / directionLength);
                        flowY = static_cast<float>(amount * directionY / directionLength);
                    }

                    int colorIndex = 0;
                    while (colorIndex < liquidCount && liquidColors[colorIndex] != sourceColor)
                        ++colorIndex;
                    if (colorIndex == liquidCount) {
                        liquidColors[liquidCount] = sourceColor;
                        ++liquidCount;
                    }
                    liquidAmounts[colorIndex] += static_cast<float>(amount);
                    liquidDirectionX[colorIndex] += flowX;
                    liquidDirectionY[colorIndex] += flowY;
                    if (sourceX == x && sourceY == y) {
                        if (source.HasDirection())
                            liquidDirectionMagnitude[colorIndex] +=
                                static_cast<float>(amount);
                    } else {
                        liquidDirectionMagnitude[colorIndex] +=
                            static_cast<float>(amount);
                    }
                }
            }

            int winningColor = -1;
            float opposingAmount = 0.0f;
            for (int i = 0; i < liquidCount; ++i) {
                if (winningColor < 0 || liquidAmounts[i] > liquidAmounts[winningColor])
                    winningColor = i;
            }

            float targetAmount = 0.0f;
            sf::Color targetColor = pixels[y][x].GetColor();
            if (winningColor >= 0) {
                for (int i = 0; i < liquidCount; ++i) {
                    if (i != winningColor)
                        opposingAmount += liquidAmounts[i];
                }
                targetAmount = liquidAmounts[winningColor] - opposingAmount;
                if (targetAmount > 0.0f) {
                    targetColor = liquidColors[winningColor];
                } else {
                    targetAmount = 0.0f;
                }
            }

            nextRow[x].SetAmount(targetAmount);
            nextRow[x].SetColor(targetColor);
            if (targetAmount > 0.0f && winningColor >= 0) {
                const float directionX = liquidDirectionX[winningColor];
                const float directionY = liquidDirectionY[winningColor];
                const float directionMagnitude = std::sqrt(
                    directionX * directionX + directionY * directionY);
                if (directionMagnitude >
                    liquidDirectionMagnitude[winningColor] * 1.0e-4f) {
                    nextRow[x].SetDirection(std::atan2(directionY, directionX));
                } else {
                    nextRow[x].ClearDirection();
                }
            } else {
                nextRow[x].ClearDirection();
            }
            nextRow[x].SetWall(false);
        }
    }

    pixels.swap(pixels_next);
    }
}


double Map::GetTotalAmount() {
    double sum = 0.0;
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            sum += pixels[i][j].GetAmount();
        }
    }
    return sum;
}
