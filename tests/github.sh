#!/bin/bash

# CMake into build directory
echo -e "\e[36m***Running CMake..."
CC=clang CXX=clang++ cmake -G Ninja -B build -DUSCC_LLVM_LIB_DIR="/usr/lib/llvm-15/lib" -DUSCC_LLVM_INCLUDE_DIR="/usr/include/llvm-15;/usr/include/llvm-c-15" || { echo "::error::CMake failed to generate the project!"; exit 1; }
cd build
build_failed=0

echo -e "\e[36m***Building uscc..."
cmake --build . --config Debug | tee -a diagnostics.txt 
if [ "${PIPESTATUS[0]}" -ne "0" ] ; then
    echo "::error::Code for uscc did not compile! Check build log for further info."
    echo -e "## \xF0\x9F\x9A\xA8\xF0\x9F\x9A\xA8 ${PA_TO_TEST} Unit Tests could not compile USCC! ALL tests fail for a pass rate of 0% \xF0\x9F\x98\xAD\xF0\x9F\x98\xAD" >> ${GITHUB_STEP_SUMMARY}
    echo "### Build Log"  >> ${GITHUB_STEP_SUMMARY}
    echo -n "<pre>" >> ${GITHUB_STEP_SUMMARY}
    cat diagnostics.txt >> ${GITHUB_STEP_SUMMARY}
    echo "</pre>" >> ${GITHUB_STEP_SUMMARY}
    build_failed=1
fi

cd ..
if [[ "$build_failed" == 1 ]] ; then
	exit 1
fi

cd tests
test_file="testParse.py"

echo -e "\e[36m***Running tests for ${PA_TO_TEST}..."

case ${PA_TO_TEST} in
    pa1)
        test_file="testParse.py"
        ;;
    pa2)
        test_file="testSemant.py"
        ;;
    pa3)
        test_file="testEmit.py"
        ;;
    pa4)
        test_file="testEmit.py"
        ;;
    pa5)
        test_file="testOpt.py"
        ;;
    pa6)
        test_file="testAsm.py"
        ;;
esac

python3 $test_file
if [ "${PIPESTATUS[0]}" -ne "0" ] ; then
    echo "::error::Not all tests passed!"
    exit 1
fi
