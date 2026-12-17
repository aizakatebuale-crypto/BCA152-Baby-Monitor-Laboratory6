file(GLOB_RECURSE EI_SRCS
    "edge-impulse-sdk/*.c"
    "edge-impulse-sdk/*.cpp"
    "edge-impulse-sdk/*.cc"
    "model-parameters/*.cpp"
    "tflite-model/*.cpp"
)

file(GLOB_RECURSE EI_HEADERS
    "edge-impulse-sdk/*.h"
)

set(EI_INC_DIRS "." ".." "edge-impulse-sdk" "model-parameters" "tflite-model")
foreach(HDR ${EI_HEADERS})
    get_filename_component(DIR ${HDR} DIRECTORY)
    list(APPEND EI_INC_DIRS ${DIR})
endforeach()
list(REMOVE_DUPLICATES EI_INC_DIRS)

idf_component_register(
    SRCS "main.cpp" ${EI_SRCS}
    INCLUDE_DIRS ${EI_INC_DIRS}
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=missing-field-initializers)
target_compile_definitions(${COMPONENT_LIB} PRIVATE portTICK_RATE_MS=portTICK_PERIOD_MS)