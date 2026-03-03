cmake_minimum_required(VERSION 3.16)
# Force Clang - add this near the TOP, before project()
set(CMAKE_C_COMPILER   clang)
set(CMAKE_CXX_COMPILER clang++)

project(filament_avatar)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Replicate common.mk paths ---
# REPOSITORY_LOCAL_INSTALL_ROOT = <repo_root>/lib/install
# We compute it relative to this CMakeLists.txt location
get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(REPOSITORY_LOCAL_INSTALL_ROOT "${REPO_ROOT}/lib/install")

# --- Third-party install dirs ---
set(FILAMENT_INSTALL_DIR "${REPOSITORY_LOCAL_INSTALL_ROOT}/filament-v1.69.2")
set(OPENCV_INSTALL_DIR   "${REPOSITORY_LOCAL_INSTALL_ROOT}/opencv-4.12.0")
set(ASSIMP_INSTALL_DIR   "${REPOSITORY_LOCAL_INSTALL_ROOT}/assimp-v6.0.4")
set(OPENPOSE_INSTALL_DIR   "${REPOSITORY_LOCAL_INSTALL_ROOT}/openpose-v1.7.0")
set(CAFFE_INSTALL_DIR   "${REPOSITORY_LOCAL_INSTALL_ROOT}/caffe-ver-openpose")
set(FIL_LIBDIR           "${FILAMENT_INSTALL_DIR}/lib/x86_64")
set(BOOST_INSTALL_DIR   "${REPOSITORY_LOCAL_INSTALL_ROOT}/boost-1.90.0")
set(PROTOBUF_INSTALL_DIR "${REPOSITORY_LOCAL_INSTALL_ROOT}/protobuf-v3.21.12")

# --- Sources ---
set(SOURCES 
main.cpp App.cpp src/components/FilaCameraController.cpp src/listener/SDLEventListenerImpl.cpp 
src/objects/FilaPointCloud.cpp src/object_renders/InfiniteFloorBuilder.cpp 
src/object_renders/VRMBuilder.cpp src/stb_image_impl.cpp src/motion_capture/OpenPoseWrapper.cpp
src/context/RuntimeContextManager.cpp src/object_renders/PointCloudExampleBuilder.cpp src/object_renders/OpenposeExampleBuilder.cpp
src/object_renders/CameraBuilder.cpp src/object_renders/LightBuilder.cpp
src/common/utils.cpp src/motion_capture/op_human_avatar_mapping.cpp
)
add_executable(${PROJECT_NAME} ${SOURCES})

# --- Compiler flags (mirrors -std=c++17 -O2 -Wall -stdlib=libc++) ---
target_compile_options(${PROJECT_NAME} PRIVATE
    -O2
    -Wall
    -stdlib=libstdc++
    -D_LIBCPP_ENABLE_CXX17_REMOVED_FEATURES
    -DBOOST_ALL_NO_LIB  # Prevent auto-linking
    -DBOOST_SYSTEM_NO_DEPRECATED  # Boost.System is header-only
)

# --- Include dirs ---

target_include_directories(${PROJECT_NAME} PRIVATE
    ${FILAMENT_INSTALL_DIR}/include
    ${OPENCV_INSTALL_DIR}/include/opencv4
    ${ASSIMP_INSTALL_DIR}/include
    ${OPENPOSE_INSTALL_DIR}/include
    ${CAFFE_INSTALL_DIR}/include
    ${BOOST_INSTALL_DIR}/include
    ${PROTOBUF_INSTALL_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include 
)
target_include_directories(${PROJECT_NAME} PRIVATE ${SDL2_INCLUDE_DIRS})

find_package(PkgConfig REQUIRED)
pkg_check_modules(GFLAGS REQUIRED gflags)

target_include_directories(filament_avatar PRIVATE ${GFLAGS_INCLUDE_DIRS})
target_link_libraries(filament_avatar PRIVATE ${GFLAGS_LIBRARIES})

# --- SDL2 ---
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

# --- Filament static libs ---
set(FILAMENT_LIBS
    gltfio
    gltfio_core
    filamat
    filament
    utils
    filabridge
    filaflat
    geometry
    backend
    bluegl
    bluevk
    ibl
    smol-v
    camutils
    shaders
    image
    meshoptimizer
    stb
    dracodec
    uberzlib
    uberarchive
)

foreach(LIB ${FILAMENT_LIBS})
    add_library(fil_${LIB} STATIC IMPORTED)
    set_target_properties(fil_${LIB} PROPERTIES
        IMPORTED_LOCATION "${FIL_LIBDIR}/lib${LIB}.a"
    )
endforeach()

# --- OpenCV libs ---
set(OPENCV_LIBS
    opencv_imgcodecs
    opencv_imgproc
    opencv_core
    opencv_highgui
    opencv_videoio
)

set(ASSIMP_LIBS
    assimp
)
set(OPENPOSE_LIBS
    openpose
    openpose_core
    openpose_face
    openpose_hand
)

# --- Caffe dependencies for OpenPose ---
set(CAFFE_LIBS
    caffe
    caffe_proto  # May be needed
)

# --- Boost libraries needed by Caffe ---
set(BOOST_LIBS
    boost_thread
    boost_filesystem
    boost_python312  # Adjust version if needed (312 for Python 3.12)
    boost_system
)
set(PROTOBUF_LIBS
    protobuf
)


foreach(LIB ${ASSIMP_LIBS})
    add_library(assimp_${LIB} STATIC IMPORTED)
    set_target_properties(assimp_${LIB} PROPERTIES
        IMPORTED_LOCATION "${ASSIMP_INSTALL_DIR}/lib/lib${LIB}.so"
    )
endforeach()

foreach(LIB ${OPENCV_LIBS})
    add_library(cv_${LIB} SHARED IMPORTED)
    set_target_properties(cv_${LIB} PROPERTIES
        IMPORTED_LOCATION "${OPENCV_INSTALL_DIR}/lib/lib${LIB}.so"
    )
endforeach()

foreach(LIB ${OPENPOSE_LIBS})
    add_library(op_${LIB} SHARED IMPORTED)
    set_target_properties(op_${LIB} PROPERTIES
        IMPORTED_LOCATION "${OPENPOSE_INSTALL_DIR}/lib/lib${LIB}.so"
    )
endforeach()


# Find Caffe
set(CAFFE_LIBRARY_PATH "${CAFFE_INSTALL_DIR}/lib/libcaffe.so")
if(EXISTS "${CAFFE_LIBRARY_PATH}")
    message(STATUS "Found Caffe library: ${CAFFE_LIBRARY_PATH}")
    add_library(caffe_lib SHARED IMPORTED)
    set_target_properties(caffe_lib PROPERTIES
        IMPORTED_LOCATION "${CAFFE_LIBRARY_PATH}"
        INTERFACE_INCLUDE_DIRECTORIES "${CAFFE_INSTALL_DIR}/include"
    )
endif()

# Import Boost libraries (only the ones that exist)
set(BOOST_LIBS_FOUND "")
set(BOOST_LIBS_TO_CHECK
    atomic
    chrono
    container
    date_time
    exception
    filesystem
    graph
    numpy312
    program_options
    python312
    thread
)


foreach(BOOST_LIB ${BOOST_LIBS_TO_CHECK})
    set(BOOST_LIB_PATH "${BOOST_INSTALL_DIR}/lib/libboost_${BOOST_LIB}.so")
    if(EXISTS "${BOOST_LIB_PATH}")
        message(STATUS "Found Boost library: libboost_${BOOST_LIB}.so")
        add_library(boost_${BOOST_LIB} SHARED IMPORTED)
        set_target_properties(boost_${BOOST_LIB} PROPERTIES
            IMPORTED_LOCATION "${BOOST_LIB_PATH}"
        )
        list(APPEND BOOST_LIBS_FOUND boost_${BOOST_LIB})
    else()
        # Try with version suffix
        set(BOOST_LIB_PATH "${BOOST_INSTALL_DIR}/lib/libboost_${BOOST_LIB}.so.1.90.0")
        if(EXISTS "${BOOST_LIB_PATH}")
            message(STATUS "Found Boost library: libboost_${BOOST_LIB}.so.1.90.0")
            add_library(boost_${BOOST_LIB} SHARED IMPORTED)
            set_target_properties(boost_${BOOST_LIB} PROPERTIES
                IMPORTED_LOCATION "${BOOST_LIB_PATH}"
            )
            list(APPEND BOOST_LIBS_FOUND boost_${BOOST_LIB})
        else()
            message(STATUS "Boost library libboost_${BOOST_LIB} not found (skipping)")
        endif()
    endif()
endforeach()

#  Import Protobuf library
set(PROTOBUF_LIB_PATH "${PROTOBUF_INSTALL_DIR}/lib/libprotobuf.so")
if(EXISTS "${PROTOBUF_LIB_PATH}")
    message(STATUS "Found Protobuf library: ${PROTOBUF_LIB_PATH}")
    add_library(protobuf_lib SHARED IMPORTED)
    set_target_properties(protobuf_lib PROPERTIES
        IMPORTED_LOCATION "${PROTOBUF_LIB_PATH}"
        INTERFACE_INCLUDE_DIRECTORIES "${PROTOBUF_INSTALL_DIR}/include"
    )
else()
    # Try with version suffix
    set(PROTOBUF_LIB_PATH "${PROTOBUF_INSTALL_DIR}/lib/libprotobuf.so.21.12.0")
    if(EXISTS "${PROTOBUF_LIB_PATH}")
        message(STATUS "Found Protobuf library: ${PROTOBUF_LIB_PATH}")
        add_library(protobuf_lib SHARED IMPORTED)
        set_target_properties(protobuf_lib PROPERTIES
            IMPORTED_LOCATION "${PROTOBUF_LIB_PATH}"
            INTERFACE_INCLUDE_DIRECTORIES "${PROTOBUF_INSTALL_DIR}/include"
        )
    else()
        message(FATAL_ERROR "Protobuf library not found at ${PROTOBUF_INSTALL_DIR}/lib/")
    endif()
endif()

find_package(yaml-cpp REQUIRED)
target_link_libraries(filament_avatar PRIVATE yaml-cpp)


# --- Link everything ---
target_link_libraries(${PROJECT_NAME} PRIVATE
    # Filament (order matters, wrap in --start-group)
    -Wl,--start-group
    $<TARGET_LINKER_FILE:fil_gltfio>
    $<TARGET_LINKER_FILE:fil_gltfio_core>
    $<TARGET_LINKER_FILE:fil_filamat>
    $<TARGET_LINKER_FILE:fil_filament>
    $<TARGET_LINKER_FILE:fil_utils>
    $<TARGET_LINKER_FILE:fil_filabridge>
    $<TARGET_LINKER_FILE:fil_filaflat>
    $<TARGET_LINKER_FILE:fil_geometry>
    $<TARGET_LINKER_FILE:fil_backend>
    $<TARGET_LINKER_FILE:fil_bluegl>
    $<TARGET_LINKER_FILE:fil_bluevk>
    $<TARGET_LINKER_FILE:fil_ibl>
    $<TARGET_LINKER_FILE:fil_smol-v>
    $<TARGET_LINKER_FILE:fil_camutils>
    $<TARGET_LINKER_FILE:fil_shaders>
    $<TARGET_LINKER_FILE:fil_image>
    $<TARGET_LINKER_FILE:fil_meshoptimizer>
    $<TARGET_LINKER_FILE:fil_stb>
    $<TARGET_LINKER_FILE:fil_dracodec>
    $<TARGET_LINKER_FILE:fil_uberzlib>
    $<TARGET_LINKER_FILE:fil_uberarchive>
    -Wl,--end-group
    # OpenCV
    $<TARGET_LINKER_FILE:cv_opencv_imgcodecs>
    $<TARGET_LINKER_FILE:cv_opencv_imgproc>
    $<TARGET_LINKER_FILE:cv_opencv_core>
    $<TARGET_LINKER_FILE:cv_opencv_highgui>
    $<TARGET_LINKER_FILE:cv_opencv_videoio>
    $<TARGET_LINKER_FILE:assimp_assimp>
    $<TARGET_LINKER_FILE:op_openpose>
    $<TARGET_LINKER_FILE:op_openpose_core>
    $<TARGET_LINKER_FILE:op_openpose_hand>
    $<TARGET_LINKER_FILE:op_openpose_face>
    caffe_lib
    ${BOOST_LIBS_FOUND}
    protobuf_lib
    # System
    ${SDL2_LIBRARIES}
    pthread dl X11 zstd z openmpt
    c++ c++abi
)

# --- Add linker flags for rpath and library paths ---
target_link_options(${PROJECT_NAME} PRIVATE
    -Wl,-rpath,${FIL_LIBDIR}:${OPENCV_INSTALL_DIR}/lib:${OPENPOSE_INSTALL_DIR}/lib:${CAFFE_INSTALL_DIR}/lib:${BOOST_INSTALL_DIR}/lib:${PROTOBUF_INSTALL_DIR}/lib
    -Wl,--no-as-needed  # Prevent libraries from being discarded
    -Wl,--copy-dt-needed-entries  # Help with symbol resolution
    -Wl,--allow-shlib-undefined  # Allow undefined symbols in shared libraries during link
)


# --- RPATH so the binary finds shared libs at runtime ---
set_target_properties(${PROJECT_NAME} PROPERTIES
    INSTALL_RPATH "${FIL_LIBDIR}:${OPENCV_INSTALL_DIR}/lib:${OPENPOSE_INSTALL_DIR}/lib:${CAFFE_INSTALL_DIR}/lib:${BOOST_INSTALL_DIR}/lib:${PROTOBUF_INSTALL_DIR}/lib"
    BUILD_RPATH   "${FIL_LIBDIR}:${OPENCV_INSTALL_DIR}/lib:${OPENPOSE_INSTALL_DIR}/lib:${CAFFE_INSTALL_DIR}/lib:${BOOST_INSTALL_DIR}/lib:${PROTOBUF_INSTALL_DIR}/lib"
)


# --- Material compilation ---
set(MATC "${FILAMENT_INSTALL_DIR}/bin/matc")

set(MAT1_SRC "${CMAKE_CURRENT_SOURCE_DIR}/lit.mat")
set(MAT1_OUT "${CMAKE_CURRENT_BINARY_DIR}/lit.filamat")

set(MAT2_SRC "${CMAKE_CURRENT_SOURCE_DIR}/textured_lit.mat")
set(MAT2_OUT "${CMAKE_CURRENT_BINARY_DIR}/textured_lit.filamat")

add_custom_command(
    OUTPUT  "${MAT1_OUT}"
    COMMAND "${MATC}" -p desktop -a vulkan -o "${MAT1_OUT}" "${MAT1_SRC}"
    DEPENDS "${MAT1_SRC}"
    COMMENT "Compiling Filament material: lit.mat -> lit.filamat"
)

add_custom_command(
    OUTPUT  "${MAT2_OUT}"
    COMMAND "${MATC}" -p desktop -a vulkan -o "${MAT2_OUT}" "${MAT2_SRC}"
    DEPENDS "${MAT2_SRC}"
    COMMENT "Compiling Filament material: textured_lit.mat -> textured_lit.filamat"
)

add_custom_target(compile_materials ALL DEPENDS
    "${MAT1_OUT}"
    "${MAT2_OUT}"
)

add_dependencies(${PROJECT_NAME} compile_materials)

set(CMAKE_BUILD_TYPE RelWithDebInfo)  # optimized + symbols
add_compile_options(-fno-omit-frame-pointer)
add_link_options(-fno-omit-frame-pointer)
