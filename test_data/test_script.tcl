# Tcl Script for PCB BOM Audit
# This script demonstrates BOM analysis functionality

proc audit_bom {} {
    puts "====================================="
    puts "   PCB BOM Audit Report"
    puts "====================================="
    puts ""

    set total_parts 0
    set unique_parts 0
    set missing_mpn 0

    foreach item $::bom_items {
        set desig [lindex $item 0]
        set qty [lindex $item 2]
        set mpn [lindex $item 4]

        incr total_parts $qty
        incr unique_parts 1

        if {$mpn eq ""} {
            incr missing_mpn 1
            puts "WARNING: Missing MPN for $desig"
        }
    }

    puts "Total Parts: $total_parts"
    puts "Unique Part Numbers: $unique_parts"
    puts "Missing MPN: $missing_mpn"
    puts ""
    puts "====================================="
}

proc check_dfm_violations {} {
    puts "Running DFM checks..."
    set result [dfm_check -all]

    if {[llength $result] == 0} {
        puts "PASS: No DFM violations found"
    } else {
        puts "FAIL: [llength $result] violations detected"
        foreach v $result {
            puts "  - $v"
        }
    }
}

set bom_items {
    {U1 "STM32F407VGT6" 1 "ST" STM32F407VGT6 LQFP100}
    {C1 "1uF 0603" 10 "Murata" GRM188R61C105KE15 0603}
    {R1 "10K 0603" 15 "Yageo" RC0603FR-0710KL 0603}
}

audit_bom
check_dfm_violations
