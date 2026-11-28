package core;

public final class lyrdef{
    public byte actp_cva;   //需将java枚举子类转换到c值(java对应ordinal)存储
    public int indim, outdim;
    public double dexa;

    enum actp{
        ac_ReLU         ,   // = 0
        ac_ReLU6        ,
        ac_LeakyReLU    ,
        ac_Sigmoid      ,
        ac_Sigmoid_hard ,
        ac_Tanh         ,
        ac_Tanh_hard    ,
        ac_TripleLine   ,
        ac_pass         ,
    }

    public lyrdef(int indi, int outdi, actp ac_tp, double dexa){
        this.indim = indi; 
        this.outdim = outdi;
        this.dexa = dexa;
        this.actp_cva = (byte)ac_tp.ordinal();
    }
}