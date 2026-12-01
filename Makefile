NAME     := webserv
CXX      := c++
CXXFLAGS := -Wall -Wextra -Werror -std=c++98

SRC_DIR := src
INC_DIR := include
OBJ_DIR := obj

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
	PLATFORM := linux
else ifeq ($(UNAME_S),Darwin)
	PLATFORM := darwin
else
	PLATFORM := posix
endif

COMMON_SRCS   := $(shell find $(SRC_DIR) -path "$(SRC_DIR)/platform" -prune -o -type f -name "*.cpp" -print 2>/dev/null)
PLATFORM_SRCS := $(shell find $(SRC_DIR)/platform/$(PLATFORM) -type f -name "*.cpp" 2>/dev/null)
SRCS          := $(COMMON_SRCS) $(PLATFORM_SRCS)
OBJS          := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
DEPS          := $(OBJS:.o=.d)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -MMD -MP -c $< -o $@

-include $(DEPS)

clean:
	@rm -rf $(OBJ_DIR)

fclean: clean
	@rm -f $(NAME)

re: fclean all

debug: CXXFLAGS += -g3
debug: re

sanitize: CXXFLAGS += -g3 -fsanitize=address,undefined
sanitize: re

.PHONY: all clean fclean re debug sanitize
