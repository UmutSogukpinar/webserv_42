# **************************************************************************** #
# *                             Webserv Makefile                               #
# **************************************************************************** #

# Program name
NAME		:= webserv

# Compiler and flags
CXX			:=	c++
STD			:=	-std=c++98
CXXFLAGS	:=	-Wall -Wextra -Werror $(STD)
INCLUDES	:=	-I includes -I includes/config -I includes/utils

# Directories
SRC_DIR		:=	srcs
OBJ_DIR		:=	obj

# Subdirectories
CFG_DIR		:=	config
RES_DIR		:=	response
SRV_DIR		:=	server
UTILS_DIR	:=	utils

# Source and object files
SRC_FILES	:=	main.cpp										\
				$(SRV_DIR)/Server.cpp							\
				$(CFG_DIR)/SourceLocation.cpp					\
				$(CFG_DIR)/Config.cpp							\
				$(CFG_DIR)/parser/Token.cpp						\
				$(CFG_DIR)/parser/Tokenizer.cpp					\
				$(CFG_DIR)/parser/Parser.cpp					\
				$(CFG_DIR)/parser/LocationParser.cpp			\
				$(CFG_DIR)/parser/CommonDirectiveParser.cpp		\
				$(CFG_DIR)/parser/ServerDirectiveParser.cpp		\
				$(CFG_DIR)/parser/LocationDirectiveParser.cpp	\
				$(CFG_DIR)/parser/ReturnDirectiveParser.cpp		\
				$(CFG_DIR)/parser/parserUtils.cpp				\
				$(CFG_DIR)/exceptions/ConfigLocationError.cpp	\
				$(CFG_DIR)/exceptions/ConfigServerError.cpp		\
				$(CFG_DIR)/directives/ADirectiveBlocks.cpp		\
				$(CFG_DIR)/directives/Server.cpp				\
				$(CFG_DIR)/directives/Location.cpp				\
				$(CFG_DIR)/directives/ListenDirective.cpp		\
				$(CFG_DIR)/directives/LocationValidation.cpp	\
				$(UTILS_DIR)/quote.cpp							\
				$(UTILS_DIR)/sto.cpp							\
				$(RES_DIR)/Response.cpp							\


OBJ_FILES	=	$(SRC_FILES:.cpp=.o)
OBJS 		:=	$(addprefix $(OBJ_DIR)/,$(OBJ_FILES))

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
	@if [ -d $(OBJ_DIR) ]; then \
		echo "$(YELLOW)Cleaning object files...$(RESET)"; \
		rm -rf $(OBJ_DIR); \
	else \
		echo "$(RED)Object directory does not exist.$(RESET)"; \
	fi

fclean: clean
	@if [ -f $(NAME) ]; then \
		echo "$(YELLOW)Removing binary...$(RESET)"; \
		rm -f $(NAME); \
	else \
		echo "$(RED)Binary $(NAME) does not exist.$(RESET)"; \
	fi

re: fclean all

.PHONY: all clean fclean re
