package core;
import core.lyrdef;

public final class modelcfg{
    private long modeldef_handle;
   lyrdef []modeldef_src;

    static{
        System.loadLibrary("core_jni");
    }

    private native void setupmodel(lyrdef []lyrs);
    public native void cleanup(); 

    public modelcfg(lyrdef []lyrs){
        setupmodel(lyrs);
    }

    public static native void write_model_values(modelcfg src, long idx, double []w_values, double []b_values);
    public static native void dump_model_values(modelcfg src, long idx, double []w_values_dest, double []b_values_dest);
    public static native lyrdef[] dump_model_def(modelcfg src);

    public static native modelcfg read_form_file(String binpath);
    public static native void dump_to_file(modelcfg src, String filepath, String type, String macro);
}