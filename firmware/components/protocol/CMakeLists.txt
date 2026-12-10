# protocol – plain C: builds the JSON messages and parses commands.
# Header only for now; protocol.c is added in the Protocol area.
idf_component_register(INCLUDE_DIRS "."
                       REQUIRES logic)
