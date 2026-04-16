# BOM审计脚本
# 用于检查BOM中物料数量是否符合要求

namespace eval bom_audit {

# 加载BOM数据
proc load_bom {filepath} {
    variable bom_data
    set fp [open $filepath r]
    set bom_data [split [read $fp] "\n"]
    close $fp
    return [llength $bom_data]
}

# 过滤指定前缀的物料
proc filter_by_prefix {prefix} {
    variable bom_data
    set results {}
    foreach line $bom_data {
        if {[string match "${prefix}*" $line]} {
            lappend results $line
        }
    }
    return $results
}

# 检查物料数量是否低于阈值
proc check_low_quantity {threshold} {
    variable bom_data
    set issues {}
    foreach line $bom_data {
        set fields [split $line ","]
        if {[llength $fields] >= 3} {
            set qty [lindex $fields 2]
            if {$qty < $threshold} {
                lappend issues "Warning: [lindex $fields 0] quantity ($qty) below threshold"
            }
        }
    }
    return $issues
}

# 生成BOM统计报告
proc generate_report {} {
    variable bom_data
    set total 0
    set unique 0
    set seen {}
    
    foreach line $bom_data {
        if {$line eq ""} continue
        incr total
        set fields [split $line ","]
        if {[llength $fields] >= 2} {
            set part [lindex $fields 1]
            if {$part ni $seen} {
                lappend seen $part
                incr unique
            }
        }
    }
    
    puts "========================================"
    puts "         BOM 统计报告"
    puts "========================================"
    puts "总物料行数: $total"
    puts "唯一物料数: $unique"
    puts "========================================"
}

}  ;# namespace bom_audit

# 导出函数到全局命名空间
namespace eval :: {
    interp alias {} bom_load {} bom_audit::load_bom
    interp alias {} bom_filter {} bom_audit::filter_by_prefix
    interp alias {} bom_check {} bom_audit::check_low_quantity
    interp alias {} bom_report {} bom_audit::generate_report
}
