# High-Throughput Log Stream Parser & Analytics Engine
# Build with NVIDIA CUDA Toolkit (nvcc) on Linux / WSL

NVCC       := nvcc
TARGET     := log_analytics
SRC_CUDA   := main.cu parser_kernel.cu
SRC_CPP    := log_generator.cpp log_parser.cpp
CXX        := g++
NVCC_FLAGS := -O3 -std=c++17 -arch=sm_60 --expt-relaxed-constexpr
LDFLAGS    :=

.PHONY: all clean run info

all: $(TARGET)

$(TARGET): $(SRC_CUDA) $(SRC_CPP) log_generator.hpp parser_kernel.hpp log_parser.hpp
	$(NVCC) $(NVCC_FLAGS) $(SRC_CUDA) $(SRC_CPP) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

info:
	@echo "CUDA compiler: $$(which $(NVCC))"
	@$(NVCC) --version | head -n 4

clean:
	rm -f $(TARGET) *.o
