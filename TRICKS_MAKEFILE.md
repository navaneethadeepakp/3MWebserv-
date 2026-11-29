**From inside your own module folder (src/, http/, config/, ...)**

- make                -      compiles only your module (quick error check)
- make fclean         -      cleans only your module's obj/ and .a
- make -C ..          -      builds the full webserv without leaving
- make -C .. fclean   -      cleans everything, including webserv
- ../webserv          -      runs the program



**From the root folder**

- make                -       builds every module, then links webserv
- ./webserv           -       runs the program
- make clean          -       removes every module's obj/
- make fclean         -       removes every module's obj/ and .a, and webserv
- make re             -       fclean then make