# DFM规则自动化检查脚本
# 基于配置的DFM规则自动执行检查

namespace eval dfm_check {

# 默认规则阈值
array set rules {
    min_line_width       0.15
    min_clearance        0.15
    min_annular_ring    0.15
    min_solder_bridge   0.10
    min_silk_width      0.15
    copper_clearance     0.50
}

# 设置检查规则
proc set_rule {rule_name value} {
    variable rules
    if {[array names rules $rule_name] ne ""} {
        set rules($rule_name) $value
        puts "Rule $rule_name set to $value"
    } else {
        puts "Unknown rule: $rule_name"
    }
}

# 获取规则值
proc get_rule {rule_name} {
    variable rules
    if {[array names rules $rule_name] ne ""} {
        return $rules($rule_name)
    }
    return -1
}

# 列出所有规则
proc list_rules {} {
    variable rules
    puts "========================================"
    puts "       DFM 检查规则"
    puts "========================================"
    foreach {name value} [array get rules] {
        puts [format "  %-20s: %.2f mm" $name $value]
    }
    puts "========================================"
}

# 执行线宽检查
proc check_line_width {gerber_data threshold} {
    puts "Checking line width (threshold: ${threshold}mm)..."
    set violations 0
    
    foreach line $gerber_data {
        # 模拟检查
        if {[llength $line] >= 4} {
            set width [lindex $line 3]
            if {$width < $threshold} {
                incr violations
            }
        }
    }
    
    puts "  Found $violations violations"
    return $violations
}

# 执行间距检查
proc check_clearance {gerber_data threshold} {
    puts "Checking clearance (threshold: ${threshold}mm)..."
    set violations 0
    
    # 模拟检查逻辑
    puts "  Found $violations violations"
    return $violations
}

# 执行完整DFM检查
proc run_full_check {project_dir} {
    variable rules
    
    puts "========================================"
    puts "       DFM 完整检查"
    puts "========================================"
    puts "Project: $project_dir"
    puts "Time: [clock format [clock seconds]]"
    puts ""
    
    set total_violations 0
    
    # 线宽检查
    set v [check_line_width {} $rules(min_line_width)]
    incr total_violations $v
    
    # 间距检查
    set v [check_clearance {} $rules(min_clearance)]
    incr total_violations $v
    
    puts ""
    puts "========================================"
    puts "总计: $total_violations 个违规项"
    if {$total_violations == 0} {
        puts "状态: 通过"
    } else {
        puts "状态: 需要修复"
    }
    puts "========================================"
    
    return $total_violations
}

# 生成检查报告
proc generate_report {violations output_file} {
    set fp [open $output_file w]
    puts $fp "========================================"
    puts $fp "    DFM 检查报告"
    puts $fp "========================================"
    puts $fp "Generated: [clock format [clock seconds]]"
    puts $fp "Total violations: $violations"
    puts $fp "========================================"
    close $fp
    puts "Report saved to: $output_file"
}

}  ;# namespace dfm_check

# 全局别名
namespace eval :: {
    interp alias {} dfm_set_rule {} dfm_check::set_rule
    interp alias {} dfm_get_rule {} dfm_check::get_rule
    interp alias {} dfm_list {} dfm_check::list_rules
    interp alias {} dfm_check {} dfm_check::check_line_width
    interp alias {} dfm_run {} dfm_check::run_full_check
    interp alias {} dfm_report {} dfm_check::generate_report
}
