# Gerber文件批量导出脚本
# 用于自动化处理Gerber文件

namespace eval gerber_tools {

# Gerber层定义
array set layer_names {
    GTL "Top Copper"
    GBL "Bottom Copper"
    GTS "Top Soldermask"
    GBS "Bottom Soldermask"
    GTO "Top Silkscreen"
    GBO "Bottom Silkscreen"
    G1  "Inner Layer 1"
    G2  "Inner Layer 2"
    GTL "Top Paste"
    GBL "Bottom Paste"
    DRILL "Drill File"
}

# 加载Gerber文件
proc load_gerber {filepath} {
    puts "Loading: $filepath"
    return "OK"
}

# 导出指定层为PNG
proc export_layer_png {gerber_path output_dir layer} {
    set filename [file tail $gerber_path]
    set basename [file rootname $filename]
    set output_file [file join $output_dir "${basename}_${layer}.png"]
    
    puts "Exporting $layer layer to: $output_file"
    # 实际项目中调用渲染引擎
    return $output_file
}

# 批量导出所有层
proc batch_export {project_dir output_dir} {
    puts "========================================"
    puts "       Gerber 批量导出"
    puts "========================================"
    
    set count 0
    foreach file [glob -directory $project_dir *.gbr] {
        foreach layer [array names ::gerber_tools::layer_names] {
            export_layer_png $file $output_dir $layer
            incr count
        }
    }
    
    puts "导出完成: $count 个文件"
    puts "========================================"
}

# 验证Gerber文件完整性
proc validate_gerber {filepath} {
    set issues {}
    
    # 检查文件是否存在
    if {![file exists $filepath]} {
        lappend issues "File not found: $filepath"
        return $issues
    }
    
    # 检查文件大小
    set size [file size $filepath]
    if {$size < 100} {
        lappend issues "File too small: $filepath ($size bytes)"
    }
    
    # 检查格式标记
    set fp [open $filepath r]
    set content [read $fp]
    close $fp
    
    if {![string match "*G04*" $content] && ![string match "*M02*" $content]} {
        lappend issues "Invalid Gerber format: $filepath"
    }
    
    return $issues
}

}  ;# namespace gerber_tools

# 全局别名
namespace eval :: {
    interp alias {} gerber_load {} gerber_tools::load_gerber
    interp alias {} gerber_export {} gerber_tools::export_layer_png
    interp alias {} gerber_batch {} gerber_tools::batch_export
    interp alias {} gerber_validate {} gerber_tools::validate_gerber
}
