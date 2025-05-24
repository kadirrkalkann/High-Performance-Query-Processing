##
# PQLITE dbinspect
#

INCLUDE_DIR := ../../include

CXX ?= g++
COMMON_FLAGS := -std=c++20 -g -Wall -pthread  -march=native -lfmt -I$(INCLUDE_DIR) -I$(INCLUDE_DIR)/provided -I$(INCLUDE_DIR)/p2c 

ifeq ($(target),release)
	FLAGS := ${COMMON_FLAGS} -O3
else
	FLAGS := ${COMMON_FLAGS} -fsanitize=address,undefined -O0
endif

PROVIDED_HPP := io.hpp tpch.hpp types.hpp perfevent.hpp parallel.hpp
STUDENT_HPP := hashtable.hpp
INCLUDES := $(addprefix $(INCLUDE_DIR)/provided/, $(PROVIDED_HPP)) $(addprefix $(INCLUDE_DIR)/, $(STUDENT_HPP))

default: clean
	$(CXX) dbinspect.cpp -o dbinspect.out $(FLAGS) 

clean:
	rm -f dbinspect.out	