package br.com.bcm_topicosavan

import android.content.Context
import android.graphics.*
import android.util.AttributeSet
import android.view.View
import android.widget.ProgressBar
import kotlin.math.*

class DialFace(context: Context, attrs: AttributeSet?) : View(context, attrs) {
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val cyan = Color.rgb(76,214,251)
    private val muted = Color.rgb(134,147,152)
    private var value: Int? = null
    private var speedDial = true
    private var wiperOn = false
    private var locked = false
    fun update(isSpeed: Boolean, newValue: Int?, wiper: Boolean = false, doorLocked: Boolean = false) {
        speedDial = isSpeed; value = newValue; wiperOn = wiper; locked = doorLocked; invalidate()
    }
    override fun onMeasure(w: Int,h: Int) {
        val cap = (230 * resources.displayMetrics.density).toInt()
        val width = if (MeasureSpec.getMode(w)==MeasureSpec.UNSPECIFIED) cap else MeasureSpec.getSize(w)
        val side = min(width, cap)
        setMeasuredDimension(resolveSize(side,w),resolveSize(side,h))
    }
    private fun circle(c: Canvas,r: Float,color: Int,stroke: Float=0f) {
        p.color=color; p.style=if(stroke>0) Paint.Style.STROKE else Paint.Style.FILL; p.strokeWidth=stroke
        c.drawCircle(0f,0f,r,p)
    }
    private fun radial(c: Canvas,angle: Float,start: Float,end: Float,color: Int,stroke: Float) {
        val a=Math.toRadians(angle.toDouble()); val x=cos(a).toFloat(); val y=sin(a).toFloat()
        p.color=color;p.style=Paint.Style.STROKE;p.strokeWidth=stroke;p.strokeCap=Paint.Cap.ROUND
        c.drawLine(x*start,y*start,x*end,y*end,p)
    }
    private fun label(c: Canvas,angle: Float,r: Float,label: String,color: Int) {
        val a=Math.toRadians(angle.toDouble());p.color=color;p.style=Paint.Style.FILL;p.textSize=8.8f
        p.typeface=Typeface.create("sans-serif",Typeface.NORMAL);p.textAlign=Paint.Align.CENTER
        c.drawText(label,cos(a).toFloat()*r,sin(a).toFloat()*r-(p.ascent()+p.descent())/2,p)
    }
    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        canvas.save();canvas.translate(width/2f,height/2f); val scale=min(width,height)/200f;canvas.scale(scale,scale)
        circle(canvas,97f,Color.rgb(17,19,24));circle(canvas,97f,cyan,2.7f);circle(canvas,91f,Color.rgb(24,75,91),1.4f)
        circle(canvas,53f,Color.rgb(12,14,19));circle(canvas,53f,cyan,1.2f)
        if (speedDial) {
            for (i in 0..8) {
                val a=135f+i*33.75f;val color=when(i){1->Color.YELLOW;8->Color.RED;else->Color.LTGRAY}
                radial(canvas,a,74f,83f,Color.LTGRAY,1.5f);label(canvas,a,66f,(i*20).toString(),color)
            }
            value?.let { radial(canvas,135f+it.coerceIn(0,160)*270f/160f,81f,89f,Color.rgb(239,68,68),3f) }
        } else {
            val angles=listOf(135f,180f,240f,300f); val labels=listOf("OFF","LANT","BAIXO","ALTO")
            angles.forEachIndexed { i,a -> radial(canvas,a,79f,87f,Color.LTGRAY,1.5f);label(canvas,a,67f,labels[i],if(i==value) cyan else muted) }
            radial(canvas,0f,79f,87f,Color.LTGRAY,1.5f);label(canvas,0f,67f,"LIMP",if(wiperOn) cyan else muted)
            radial(canvas,45f,79f,87f,Color.LTGRAY,1.5f);label(canvas,45f,67f,"TRAV",if(locked) Color.rgb(34,197,94) else muted)
            value?.takeIf { it in angles.indices }?.let { radial(canvas,angles[it],82f,91f,Color.rgb(239,68,68),3f) }
        }
        canvas.restore()
    }
}
class SegmentedBar(context: Context, attrs: AttributeSet?) : ProgressBar(context, attrs) {
    private val p=Paint(Paint.ANTI_ALIAS_FLAG)
    override fun onDraw(c: Canvas) {
        val gap=3*resources.displayMetrics.density;val w=(width-gap*7)/8f
        if(w<=0) return
        for(i in 0..7){val x=i*(w+gap);p.color=Color.rgb(42,46,51);c.drawRect(x,0f,x+w,height.toFloat(),p)
            val amount=(progress/100f*8-i).coerceIn(0f,1f);p.color=progressTintList?.defaultColor?:Color.CYAN
            c.drawRect(x,0f,x+w*amount,height.toFloat(),p)}
    }
}
