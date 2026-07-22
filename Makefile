# **************************************************************************** #
# *                             Webserv Makefile                               #
# **************************************************************************** #

# Program name
NAME		:= webserv

# ======== Compiler and flags ========
CXX			:=	c++
STD			:=	-std=c++98
CXXFLAGS	:=	-Wall -Wextra -Werror $(STD)
INCLUDES	:=	-I includes -I includes/config -I includes/utils

# ======== Directories ========
SRC_DIR		:=	srcs
OBJ_DIR		:=	obj

# ======== Subdirectories ========
CFG_DIR		:=	config
HTTP_DIR	:=	http
SRV_DIR		:=	server
UTILS_DIR	:=	utils
CGI_DIR		:=	cgi

# ======== Source and object files ========
SRC_FILES	:=	main.cpp										\
				$(CFG_DIR)/directives/ACommonDirectives.cpp		\
				$(CFG_DIR)/directives/ListenDirective.cpp		\
				$(CFG_DIR)/directives/Location.cpp				\
				$(CFG_DIR)/directives/LocationValidation.cpp	\
				$(CFG_DIR)/directives/Server.cpp				\
				$(CFG_DIR)/exceptions/ConfigLocationError.cpp	\
				$(CFG_DIR)/exceptions/ConfigServerError.cpp		\
				$(CFG_DIR)/parser/CommonDirectiveParser.cpp		\
				$(CFG_DIR)/parser/ListenDirectiveParser.cpp		\
				$(CFG_DIR)/parser/LocationDirectiveParser.cpp	\
				$(CFG_DIR)/parser/LocationParser.cpp			\
				$(CFG_DIR)/parser/Parser.cpp					\
				$(CFG_DIR)/parser/parserUtils.cpp				\
				$(CFG_DIR)/parser/ReturnDirectiveParser.cpp		\
				$(CFG_DIR)/parser/ServerDirectiveParser.cpp		\
				$(CFG_DIR)/parser/Token.cpp						\
				$(CFG_DIR)/parser/Tokenizer.cpp					\
				$(CFG_DIR)/Config.cpp							\
				$(CFG_DIR)/SourceLocation.cpp					\
				$(HTTP_DIR)/Request.cpp							\
				$(HTTP_DIR)/resolveServer.cpp					\
				$(HTTP_DIR)/Response.cpp						\
				$(SRV_DIR)/exceptions/ServerError.cpp			\
				$(SRV_DIR)/process/process.cpp					\
				$(SRV_DIR)/process/redirectProcess.cpp		\
				$(SRV_DIR)/process/cgiResponse.cpp				\
				$(SRV_DIR)/process/autoIndex.cpp				\
				$(SRV_DIR)/process/UploadHandler.cpp			\
				$(SRV_DIR)/process/staticProcess.cpp			\
				$(SRV_DIR)/context/connection/Connection.cpp	\
				$(SRV_DIR)/context/connection/connectionCgi.cpp	\
				$(SRV_DIR)/context/connection/connectionChunkedRead.cpp \
				$(SRV_DIR)/context/connection/connectionRead.cpp	\
				$(SRV_DIR)/context/ASocketContext.cpp			\
				$(SRV_DIR)/context/listener/ListenerContext.cpp	\
				$(SRV_DIR)/context/client/ClientContext.cpp	\
				$(SRV_DIR)/context/client/clientCgi.cpp		\
				$(SRV_DIR)/context/client/clientRead.cpp		\
				$(SRV_DIR)/context/client/clientWrite.cpp	\
				$(SRV_DIR)/context/cgi/CgiContext.cpp			\
				$(SRV_DIR)/init/setupSockets.cpp				\
				$(SRV_DIR)/init/createSockets.cpp				\
				$(SRV_DIR)/serverLoop.cpp						\
				$(SRV_DIR)/ListenRunTime.cpp					\
				$(SRV_DIR)/Server.cpp							\
				$(CGI_DIR)/CGIHandler.cpp						\
				$(CGI_DIR)/CGIRequestSetup.cpp				\
				$(CGI_DIR)/CGIEnvironment.cpp				\
				$(CGI_DIR)/CGIExecute.cpp						\
				$(CGI_DIR)/CGIInput.cpp						\
				$(CGI_DIR)/CGIOutput.cpp					\
				$(CGI_DIR)/CGIProcess.cpp					\
				$(CGI_DIR)/CGIError.cpp							\
				$(UTILS_DIR)/str.cpp							\
				$(UTILS_DIR)/sto.cpp							\
				$(UTILS_DIR)/free.cpp							\
				$(UTILS_DIR)/epoll.cpp							\
				$(UTILS_DIR)/file.cpp


OBJ_FILES	=	$(SRC_FILES:.cpp=.o)
OBJS 		:=	$(addprefix $(OBJ_DIR)/,$(OBJ_FILES))

# ======== Colors ========

RED			:= \033[0;31m
GREEN		:= \033[0;32m
BLUE		:= \033[1;34m
YELLOW		:= \033[1;33m
RESET		:= \033[0m

# ======== Rules ========

all: $(NAME)

$(NAME): $(OBJS)
	@echo "$(BLUE)Linking: $(NAME)$(RESET)"
	@$(CXX) $(CXXFLAGS) $(INCLUDES) $(OBJS) -o $(NAME)
	@echo "$(GREEN)Build complete ✔$(RESET)"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	@echo "$(YELLOW)Compiling: $<$(RESET)"
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(OBJ_DIR):
	@mkdir -p $(OBJ_DIR)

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
