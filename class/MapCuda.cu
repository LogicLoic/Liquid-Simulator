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

extern "C" __global__ void UpdateKernel(const CudaPixel* current, CudaPixel* next,
    int width, int height, float directionalStrength) {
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
    const int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1};
    const int dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    const float weights[8] = {1.0f, 1.0f, 1.0f, 1.0f,
        0.707f, 0.707f, 0.707f, 0.707f};

    for (int sourceY = firstSourceY; sourceY <= lastSourceY; ++sourceY) {
        for (int sourceX = firstSourceX; sourceX <= lastSourceX; ++sourceX) {
            const CudaPixel& source = current[sourceY * width + sourceX];
            if ((source.flags & 1u) != 0 || source.amount <= 0.0f)
                continue;

            float amount = 0.0f;
            float flowX = 0.0f;
            float flowY = 0.0f;
            if (sourceX == x && sourceY == y) {
                float distributed = 0.0f;
                for (int i = 0; i < 8; ++i) {
                    const int nx = x + dx[i];
                    const int ny = y + dy[i];
                    if (nx < 0 || nx >= width || ny < 0 || ny >= height ||
                        (current[ny * width + nx].flags & 1u) != 0)
                        continue;
                    const float inverseLength =
                        dx[i] != 0 && dy[i] != 0 ? 0.7071067811865475f : 1.0f;
                    const float alignment =
                        (dx[i] * source.directionX + dy[i] * source.directionY) *
                        inverseLength;
                    distributed += source.amount * 0.05f * weights[i] *
                        (1.0f + directionalStrength * alignment);
                }
                amount = source.amount - distributed;
                if (amount < 0.0f)
                    amount = 0.0f;
                flowX = amount * source.directionX;
                flowY = amount * source.directionY;
            } else {
                const int offsetX = x - sourceX;
                const int offsetY = y - sourceY;
                const float inverseLength =
                    offsetX != 0 && offsetY != 0 ? 0.7071067811865475f : 1.0f;
                const float alignment =
                    (offsetX * source.directionX + offsetY * source.directionY) *
                    inverseLength;
                const float weight = offsetX != 0 && offsetY != 0 ? 0.707f : 1.0f;
                amount = source.amount * 0.05f * weight *
                    (1.0f + directionalStrength * alignment);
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
