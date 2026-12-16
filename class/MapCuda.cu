struct CudaPixel {
    float amount;
    float directionX;
    float directionY;
    float direction;
    unsigned int color;
    unsigned int flags;
};

__device__ unsigned int GetColorKey(const CudaPixel& pixel) {
    return pixel.color;
}

extern "C" __global__ void ComputeExpansionShares(const CudaPixel* current,
    float* expansionShares, int width, int height, float directionalStrength) {
    const int index = blockIdx.x * blockDim.x + threadIdx.x;
    const int count = width * height;
    if (index >= count)
        return;

    const int x = index % width;
    const int y = index / width;
    const CudaPixel& cell = current[index];
    if ((cell.flags & 1u) != 0) {
        for (int i = 0; i < 9; ++i)
            expansionShares[index * 9 + i] = 0.0f;
        return;
    }

    const int dx[9] = {-1, 0, 1, -1, 0, 1, -1, 0, 1};
    const int dy[9] = {-1, -1, -1, 0, 0, 0, 1, 1, 1};
    float neighborWeights[9] = {};
    for (int i = 0; i < 9; ++i)
        expansionShares[index * 9 + i] = 0.0f;
    int neighborCount = 0;
    float totalWeight = 1.0f;
    for (int i = 0; i < 9; ++i) {
        if (i == 4)
            continue;
        const int nx = x + dx[i];
        const int ny = y + dy[i];
        if (nx < 0 || nx >= width || ny < 0 || ny >= height ||
            (current[ny * width + nx].flags & 1u) != 0)
            continue;
        if (dx[i] != 0 && dy[i] != 0 &&
            ((current[y * width + nx].flags & 1u) != 0 ||
                (current[ny * width + x].flags & 1u) != 0))
            continue;

        const float inverseLength =
            dx[i] != 0 && dy[i] != 0 ? 0.7071067811865475f : 1.0f;
        const float alignment = (dx[i] * cell.directionX +
            dy[i] * cell.directionY) * inverseLength;
        const float weight = 1.0f + directionalStrength * alignment;
        neighborWeights[i] = weight;
        totalWeight += weight;
        ++neighborCount;
    }

    if (neighborCount == 0)
        totalWeight = 1.0f;
    expansionShares[index * 9 + 4] = cell.amount / totalWeight;
    for (int i = 0; i < 9; ++i) {
        if (i != 4 && neighborWeights[i] > 0.0f)
            expansionShares[index * 9 + i] =
                cell.amount * neighborWeights[i] / totalWeight;
    }
}

extern "C" __global__ void UpdateKernel(const CudaPixel* current, CudaPixel* next,
    const float* expansionShares, int width, int height) {
    const int index = blockIdx.x * blockDim.x + threadIdx.x;
    const int count = width * height;
    if (index >= count)
        return;

    const int x = index % width;
    const int y = index / width;
    const CudaPixel& cell = current[index];
    if ((cell.flags & 1u) != 0) {
        next[index] = {0.0f, 0.0f, 0.0f, 0.0f, 0x6e6e6effu, 1u};
        return;
    }

    unsigned int colors[9];
    float amounts[9] = {};
    float directionX[9] = {};
    float directionY[9] = {};
    float directionMagnitude[9] = {};
    int liquidCount = 0;
    const int firstSourceY = y > 0 ? y - 1 : 0;
    const int lastSourceY = y + 1 < height ? y + 1 : height - 1;
    const int firstSourceX = x > 0 ? x - 1 : 0;
    const int lastSourceX = x + 1 < width ? x + 1 : width - 1;
    for (int sourceY = firstSourceY; sourceY <= lastSourceY; ++sourceY) {
        for (int sourceX = firstSourceX; sourceX <= lastSourceX; ++sourceX) {
            const CudaPixel& source = current[sourceY * width + sourceX];
            if ((source.flags & 1u) != 0 || source.amount <= 0.0f)
                continue;
            if (sourceX != x && sourceY != y &&
                ((current[sourceY * width + x].flags & 1u) != 0 ||
                    (current[y * width + sourceX].flags & 1u) != 0))
                continue;

            const int expansionIndex =
                (y - sourceY + 1) * 3 + (x - sourceX + 1);
            const float amount = expansionShares[
                (sourceY * width + sourceX) * 9 + expansionIndex];
            if (amount <= 0.0f)
                continue;
            float flowX = 0.0f;
            float flowY = 0.0f;
            if (sourceX == x && sourceY == y) {
                flowX = amount * source.directionX;
                flowY = amount * source.directionY;
            } else {
                const int offsetX = x - sourceX;
                const int offsetY = y - sourceY;
                const float inverseLength =
                    offsetX != 0 && offsetY != 0 ? 0.7071067811865475f : 1.0f;
                flowX = amount * offsetX * inverseLength;
                flowY = amount * offsetY * inverseLength;
            }

            const unsigned int sourceColor = GetColorKey(source);
            int colorIndex = 0;
            while (colorIndex < liquidCount && colors[colorIndex] != sourceColor)
                ++colorIndex;
            if (colorIndex == liquidCount)
                colors[liquidCount++] = sourceColor;
            amounts[colorIndex] += amount;
            directionX[colorIndex] += flowX;
            directionY[colorIndex] += flowY;
            if (sourceX != x || sourceY != y || (source.flags & 2u) != 0)
                directionMagnitude[colorIndex] += amount;
        }
    }

    int winningColor = -1;
    for (int i = 0; i < liquidCount; ++i) {
        if (winningColor < 0 || amounts[i] > amounts[winningColor])
            winningColor = i;
    }

    float targetAmount = 0.0f;
    unsigned int targetColor = cell.color;
    if (winningColor >= 0) {
        float opposingAmount = 0.0f;
        for (int i = 0; i < liquidCount; ++i) {
            if (i != winningColor)
                opposingAmount += amounts[i];
        }
        targetAmount = amounts[winningColor] - opposingAmount;
        if (targetAmount > 0.0f)
            targetColor = colors[winningColor];
        else
            targetAmount = 0.0f;
    }

    float outputDirectionX = 0.0f;
    float outputDirectionY = 0.0f;
    float outputDirection = 0.0f;
    unsigned int outputFlags = 0;
    if (targetAmount > 0.0f && winningColor >= 0) {
        const float flowX = directionX[winningColor];
        const float flowY = directionY[winningColor];
        const float magnitude = sqrtf(flowX * flowX + flowY * flowY);
        if (magnitude > directionMagnitude[winningColor] * 1.0e-4f) {
            outputDirection = atan2f(flowY, flowX);
            outputDirectionX = cosf(outputDirection);
            outputDirectionY = sinf(outputDirection);
            outputFlags = 2u;
        }
    }
    next[index] = {targetAmount, outputDirectionX, outputDirectionY,
        outputDirection, targetColor, outputFlags};
}
