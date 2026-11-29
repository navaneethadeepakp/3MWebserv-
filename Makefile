NAME     = webserv
CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98

SERVER_DIR = ./src/
SERVER_LIB = $(SERVER_DIR)server.a

# HTTP_DIR = ./http/                     (Supriya)
# HTTP_LIB = $(HTTP_DIR)http.a

# CONFIG_DIR = ./config/                 (Ursila)
# CONFIG_LIB = $(CONFIG_DIR)config.a

LIBS = $(SERVER_LIB)

all: $(NAME)

$(SERVER_LIB): FORCE
	make -C $(SERVER_DIR) -s

$(NAME): $(LIBS)
	$(CXX) $(CXXFLAGS) $(LIBS) -o $(NAME)

clean:
	make -C $(SERVER_DIR) clean -s

fclean: clean
	make -C $(SERVER_DIR) fclean -s
	rm -f $(NAME)

re: fclean all

FORCE:

.PHONY: all clean fclean re FORCE