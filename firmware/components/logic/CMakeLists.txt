# logic – plain C: the plant's types, mood rules, waterer and settings.
# Each .c file is added here as its module is written.
idf_component_register(SRCS "settings.c" "waterer.c" "mood.c"
                       INCLUDE_DIRS ".")
