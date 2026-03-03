# Compilador y flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I include
LDFLAGS = 

# Directorios
SRC_DIR = src
BUILD_DIR = build
INCLUDE_DIR = include

# Archivos fuente
SOURCES = $(wildcard $(SRC_DIR)/structures/*.cpp) \
          $(wildcard $(SRC_DIR)/commands/*.cpp) \
          $(wildcard $(SRC_DIR)/utils/*.cpp)

# Archivos objeto
OBJECTS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SOURCES))

# Ejecutable
TARGET = extreamfs

# Regla principal
all: $(TARGET)

# Crear ejecutable
$(TARGET): $(OBJECTS) $(BUILD_DIR)/main.o
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Compilación exitosa: $(TARGET)"

# Compilar archivos .cpp a .o
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Compilar main.cpp
$(BUILD_DIR)/main.o: $(SRC_DIR)/main.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Limpiar archivos compilados
clean:
	rm -rf $(BUILD_DIR)/*.o $(BUILD_DIR)/*/*.o $(TARGET)
	@echo "Limpieza completada"

# Limpiar todo incluyendo ejecutable
clean-all: clean
	rm -rf $(BUILD_DIR)
	@echo "Limpieza completa"

# Ejecutar el programa
run: $(TARGET)
	./$(TARGET)

# Compilar y ejecutar
test: all run

# Crear directorios necesarios
dirs:
	@mkdir -p $(BUILD_DIR)/structures
	@mkdir -p $(BUILD_DIR)/commands
	@mkdir -p $(BUILD_DIR)/utils
	@mkdir -p disks

.PHONY: all clean clean-all run test dirs
