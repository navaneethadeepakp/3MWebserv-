NAME     = server.a
CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98
INCLUDES = -I../includes -I.

SRCS     = main.cpp server/Listener.cpp server/Server.cpp server/Connection.cpp \
			server/ServerCgi.cpp \
			cgi/CgiProcess.cpp cgi/CgiStart.cpp

OBJDIR   = obj
OBJS     = $(SRCS:%.cpp=$(OBJDIR)/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	ar rcs $(NAME) $(OBJS)

$(OBJDIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf $(OBJDIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re