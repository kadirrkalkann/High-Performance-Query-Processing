##
# High Performance Query Processing Practical Course - Summer 25
#

INCLUDE_DIR := include

CXX ?= g++
COMMON_FLAGS := -std=c++23 -g -Wall -pthread  -march=native -lfmt -I$(INCLUDE_DIR) -I$(INCLUDE_DIR)/provided -I$(INCLUDE_DIR)/p2c 

ifeq ($(target),release)
	FLAGS := ${COMMON_FLAGS} -O3
else
	FLAGS := ${COMMON_FLAGS} -fsanitize=address,undefined -O0
endif

PROVIDED_HPP := io.hpp tpch.hpp types.hpp perfevent.hpp parallel.hpp
STUDENT_HPP := hashtable.hpp
INCLUDES := $(addprefix $(INCLUDE_DIR)/provided/, $(PROVIDED_HPP)) $(addprefix $(INCLUDE_DIR)/, $(STUDENT_HPP))

clean:
	rm -f queries/*.out tools/qaas/*.out
.PHONY: clean

# also clean the generated cpp files
clean_gen: clean
	rm -f **/gen.cpp
.PHONY: clean_gen

tools/qaas/optimizer.out: tools/qaas/*.hpp tools/qaas/planConverter.cpp
	$(CXX) tools/qaas/planConverter.cpp -o tools/qaas/optimizer.out $(FLAGS) 

optimizer: tools/qaas/optimizer.out

tools/qaas/result_fetcher.out: tools/qaas/*.hpp tools/qaas/resultMaterializer.cpp
	$(CXX) tools/qaas/resultMaterializer.cpp -o tools/qaas/result_fetcher.out $(FLAGS) 

result_fetcher: tools/qaas/result_fetcher.out

# query optimization
definitions/%: queries/definitions/%/definition.sql optimizer result_fetcher
	./tools/qaas/optimizer.out $* | clang-format --style=WebKit > queries/definitions/$*/definition.cpp
	./tools/qaas/result_fetcher.out queries/definitions/$* | clang-format --style=WebKit > queries/definitions/$*/result.hpp
.SECONDARY: queries/definitions/%/definition.cpp  # only optimize the query once

# compile the generating code
codegen/%: definitions/%
	$(CXX) -o codegen.out queries/definitions/$*/definition.cpp $(FLAGS) 

# generate query executing code
gen/%: codegen/%
	./codegen.out | clang-format --style=WebKit | tee queries/gen/$*.cpp
	test -s queries/gen/$*.cpp || rm queries/gen/$*.cpp 
# remove empty file so that make fails
.SECONDARY: %/gen.cpp  # keep generated code for debugging

# compile the generated code
%: gen/%
	@ln -sf queries/gen/$*.cpp gen.cpp
	$(CXX) -o queries/executables/$*.out $(FLAGS) queryFrame.cpp
