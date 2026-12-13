file(GLOB_RECURSE EI_SRCS
    "../edge-impulse-sdk/*.c"
    "../edge-impulse-sdk/*.cpp"
    "../model-parameters/*.cpp"
    "../tflite-model/*.cpp"
)

idf_component_register(
    SRCS "main.cpp" ${EI_SRCS}
    INCLUDE_DIRS "." ".." "../edge-impulse-sdk" "../model-parameters" "../tflite-model"
)