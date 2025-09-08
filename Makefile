# **************************************************************************** #
#                               Webserv Makefile                               #
# **************************************************************************** #

# Program name
NAME		:= webserv

# Compiler and flags
CXX			:=	c++
STD			:=	-std=c++98
CXXFLAGS	:=	-Wall -Wextra -Werror $(STD)
INCLUDES	:=	-I includes -I includes/server -I includes/utils

# Directories
SRC_DIR		:=	srcs
OBJ_DIR		:=	obj

# Subdirectories
SRV_DIR		:=	server

# Source and object files
SRC_FILES	:=	main.cpp					\
				$(SRV_DIR)/Server.cpp		\

SRCS 		:= $(addprefix $(SRC_DIR)/,$(SRC_FILES))
OBJS 		:= $(addprefix $(OBJ_DIR)/,$(SRC_FILES:.cpp=.o))

# Colors
RED			:= \033[0;31m
GREEN		:= \033[0;32m
BLUE		:= \033[1;34m
YELLOW		:= \033[1;33m
RESET		:= \033[0m

# Default target
all: $(NAME)

# Build binary
$(NAME): $(OBJS)
	@echo "$(BLUE)Linking: $(NAME)$(RESET)"
	@$(CXX) $(CXXFLAGS) $(INCLUDES) $(OBJS) -o $(NAME)
	@echo "$(GREEN)Build complete ✔$(RESET)"

# Compile source files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	@echo "$(YELLOW)Compiling: $<$(RESET)"
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Create obj dir
$(OBJ_DIR):
	@mkdir -p $(OBJ_DIR)

# Clean targets
clean:
	@echo "$(YELLOW)Cleaning object files...$(RESET)"
	@rm -rf $(OBJ_DIR)

fclean: clean
	@echo "$(YELLOW)Removing binary...$(RESET)"
	@rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
