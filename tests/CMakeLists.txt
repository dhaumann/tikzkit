# set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_BINARY_DIR})

include_directories(
  ${CMAKE_BINARY_DIR}/include
  ${CMAKE_CURRENT_BINARY_DIR}
)

# Test: Node
set(TestNodeSrc TestNode.cpp)
add_executable(TestNode ${TestNodeSrc})
target_link_libraries(TestNode Qt6::Core Qt6::Test tikzkitcore)
add_test(NAME TestNode COMMAND TestNode)

# Test: MetaPos
set(TestMetaPosSrc TestMetaPos.cpp)
add_executable(TestMetaPos ${TestMetaPosSrc})
target_link_libraries(TestMetaPos Qt6::Core Qt6::Test tikzkitcore)
add_test(NAME TestMetaPos COMMAND TestMetaPos)

# Test: Value
set(TestValueSrc TestValue.cpp)
add_executable(TestValue ${TestValueSrc})
target_link_libraries(TestValue Qt6::Core Qt6::Test tikzkitcore)
add_test(NAME TestValue COMMAND TestValue)

# Test: Pos
set(TestPosSrc TestPos.cpp)
add_executable(TestPos ${TestPosSrc})
target_link_libraries(TestPos Qt6::Core Qt6::Test tikzkitcore)
add_test(NAME TestPos COMMAND TestPos)

# Document test
set(DocumentSrc documenttest.cpp)
add_executable(DocumentTest ${DocumentSrc})
target_link_libraries(DocumentTest Qt6::Core Qt6::Test tikzkitcore)
add_test(NAME DocumentTest COMMAND DocumentTest)

# Edge test
set(EdgeSrc edgetest.cpp)
add_executable(EdgeTest ${EdgeSrc})
target_link_libraries(EdgeTest Qt6::Core Qt6::Test tikzkitcore)
add_test(NAME EdgeTest COMMAND EdgeTest)

# TikzDocument test
set(TikzDocumentSrc tikzdocumenttest.cpp)
add_executable(TikzDocumentTest ${TikzDocumentSrc})
target_link_libraries(TikzDocumentTest Qt6::Core Qt6::Test tikzkitcore tikzkitui)
target_include_directories(TikzDocumentTest PRIVATE ${CMAKE_SOURCE_DIR}/src/qtpropertybrowser/src)
add_test(NAME TikzDocumentTest COMMAND TikzDocumentTest)

# Shape test
option(SHAPE_TEST_PDFLATEX "Create the TeX images in ShapeTest (slow)" ON)
set(SHAPES_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/data/shapes)
set(SHAPES_BUILD_DIR ${CMAKE_CURRENT_BINARY_DIR}/data/shapes)
add_executable(ShapeTest ShapeTest.cpp ShapeParser.cpp ImageDiffer.cpp)
target_link_libraries(ShapeTest Qt6::Core Qt6::Widgets Qt6::Test tikzkitcore tikzkitui)
target_compile_definitions(ShapeTest PRIVATE
    SHAPES_SOURCE_DIR="${SHAPES_SOURCE_DIR}"
    SHAPES_BUILD_DIR="${SHAPES_BUILD_DIR}"
    SHAPES_PDFLATEX=$<BOOL:${SHAPE_TEST_PDFLATEX}>
)
add_test(NAME ShapeTest COMMAND ShapeTest)

# accept the generated files of the last run of ShapeTest as new references
add_custom_target(update_shapes
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_DIR=${SHAPES_SOURCE_DIR}
        -DBUILD_DIR=${SHAPES_BUILD_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/UpdateShapes.cmake
    VERBATIM
)

# kate: indent-width 4; replace-tabs on;
