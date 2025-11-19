#!/bin/bash

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Directories
TESTCASES_DIR="../testcases"
OUTPUTS_DIR="../outputs"
PHASE2_EXEC="./phase2"

# Testcases to skip
SKIP_TESTCASES=(  )

# Create outputs directory if it doesn't exist
mkdir -p "$OUTPUTS_DIR"

# Check if phase2 executable exists
if [ ! -f "$PHASE2_EXEC" ]; then
    echo -e "${RED}Error: $PHASE2_EXEC not found. Please build phase2 first.${NC}"
    exit 1
fi

# Check if testcases directory exists
if [ ! -d "$TESTCASES_DIR" ]; then
    echo -e "${RED}Error: $TESTCASES_DIR directory not found.${NC}"
    exit 1
fi

echo -e "${YELLOW}Starting Phase 2 tests...${NC}"
echo "================================"
echo -e "${YELLOW}Skipping testcases: ${SKIP_TESTCASES[*]}${NC}"

# Counter for successful tests
success_count=0
total_count=0
skipped_count=0

# Find all testcase directories
for test_dir in "$TESTCASES_DIR"/testcase*; do
    if [ -d "$test_dir" ]; then
        test_name=$(basename "$test_dir")
        # Extract testcase number (e.g., testcase1 -> 1, testcase15 -> 15)
        test_num=$(echo "$test_name" | grep -o '[0-9]\+')
        total_count=$((total_count + 1))
        
        # Check if this testcase should be skipped
        if [[ " ${SKIP_TESTCASES[*]} " == *" $test_num "* ]]; then
            echo -e "\n${YELLOW}Skipping $test_name (testcase $test_num is in skip list)${NC}"
            skipped_count=$((skipped_count + 1))
            continue
        fi
        
        echo -e "\n${YELLOW}Processing $test_name...${NC}"
        
        # Construct file names with the specific naming convention
        graph_file="$test_dir/graph_${test_num}.json"
        queries_file="$test_dir/queries_phase2_${test_num}.json"
        output_file="$OUTPUTS_DIR/${test_name}_output.json"
        
        # Check for required files
        if [ ! -f "$graph_file" ]; then
            echo -e "${RED}  Missing graph_${test_num}.json${NC}"
            continue
        fi
        
        if [ ! -f "$queries_file" ]; then
            echo -e "${RED}  Missing queries_phase2_${test_num}.json${NC}"
            continue
        fi
        
        echo -e "${GREEN}  Found: graph_${test_num}.json and queries_phase2_${test_num}.json${NC}"
        
        # Run phase2
        echo "  Running: $PHASE2_EXEC $graph_file $queries_file $output_file"
        
        # Measure execution time using a simpler approach
        start_time=$(date +%s)
        "$PHASE2_EXEC" "$graph_file" "$queries_file" "$output_file"
        exit_code=$?
        end_time=$(date +%s)
        
        execution_time=$((end_time - start_time))
        
        if [ $exit_code -eq 0 ]; then
            if [ -f "$output_file" ]; then
                # Check if output file has valid content
                file_size=$(stat -f%z "$output_file" 2>/dev/null || stat -c%s "$output_file" 2>/dev/null || echo "0")
                if [ "$file_size" -gt 100 ]; then  # Assuming valid JSON has at least 100 bytes
                    echo -e "${GREEN}  ✓ Success: Output saved to $output_file (${execution_time}s)${NC}"
                    success_count=$((success_count + 1))
                else
                    echo -e "${RED}  ✗ Error: Output file is too small or empty${NC}"
                fi
            else
                echo -e "${RED}  ✗ Error: Output file was not created${NC}"
            fi
        else
            echo -e "${RED}  ✗ Error: phase2 exited with code $exit_code${NC}"
        fi
    fi
done

echo ""
echo "================================"
echo -e "${YELLOW}Test Summary:${NC}"
echo -e "Total testcases found: $total_count"
echo -e "Skipped: ${YELLOW}$skipped_count${NC}"
echo -e "Attempted: $((total_count - skipped_count))"
echo -e "Successful: ${GREEN}$success_count${NC}"
echo -e "Failed: ${RED}$((total_count - skipped_count - success_count))${NC}"

if [ $success_count -eq $((total_count - skipped_count)) ]; then
    echo -e "${GREEN}All non-skipped tests completed successfully!${NC}"
else
    echo -e "${YELLOW}Some tests failed. Check the output above for details.${NC}"
fi
