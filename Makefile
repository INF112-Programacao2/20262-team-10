CXX = g++
CXXFLAGS = -Iinclude -Wall -Wextra -std=c++17
# -MMD -MP: o g++ anota de quais headers cada .o depende (arquivos .d). Assim, mudar um .hpp recompila
# todo .cpp que o inclui (antes so o .cpp alterado era recompilado e o programa podia quebrar)
DEPFLAGS = -MMD -MP
SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin

TARGET = $(BIN_DIR)/main
TESTE = $(BIN_DIR)/teste_motor

SRCS = $(wildcard $(SRC_DIR)/*.cpp)

OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SRCS))

# a suite de testes tem o proprio main e um User simplificado: entra tudo menos main.cpp e user.cpp
OBJS_TESTE = $(filter-out $(BUILD_DIR)/main.o $(BUILD_DIR)/user.o, $(OBJS))

all: directories $(TARGET)

directories:
	@mkdir -p $(BUILD_DIR) $(BIN_DIR)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

run: all
	./$(TARGET)

# make teste: compila e roda a suite do Motor do Tempo (testes/motorTempo.cpp).
# Roda dentro de build/teste_dados: a suite cria e APAGA a pasta data/ de onde estiver, entao nunca deve
# rodar na raiz do projeto (apagaria os usuarios e fazendas de verdade)
teste: directories $(TESTE)
	@mkdir -p $(BUILD_DIR)/teste_dados
	cd $(BUILD_DIR)/teste_dados && ../../$(TESTE)

$(TESTE): testes/motorTempo.cpp $(OBJS_TESTE)
	$(CXX) $(CXXFLAGS) -o $@ $^

# make docs: gera a documentacao Doxygen em docs/doxygen/html (precisa do doxygen instalado)
docs:
	doxygen Doxyfile

clean:
	rm -rf $(BUILD_DIR)/* $(BIN_DIR)/*

-include $(OBJS:.o=.d)

.PHONY: all run teste docs clean directories
