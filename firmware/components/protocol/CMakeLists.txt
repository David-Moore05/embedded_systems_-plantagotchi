# protocol – plain C: builds the JSON messages and parses commands.
idf_component_register(SRCS "protocol.c"
                       INCLUDE_DIRS "."
                       REQUIRES logic)
