package array;


public final class arr{
    private long _handle;   //c level handle

    static{
        System.loadLibrary("arrops_jni");
    }

    private native void setup_arr_handle(long len);

    public arr(long len){
        setup_arr_handle(len);
    }

    public native void cleanup();

    public native void fromarray(double []data);
    public native void toarray(double []data_dest);

    private native long len();
    private native double item(long idx);
    private native void setitem(long idx, double value);
}