#include <gst/gst.h>
#include <glib-unix.h>
#include <signal.h>

static GMainLoop *loop;

static gboolean ao_interromper(gpointer dados) {
    g_main_loop_quit(loop);
    return G_SOURCE_REMOVE;
}

static gboolean bus_call(GstBus *bus, GstMessage *msg, gpointer dados) {
    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
        GError *erro;
        gst_message_parse_error(msg, &erro, NULL);
        g_printerr("Erro: %s\n", erro->message);
        g_error_free(erro);
        g_main_loop_quit(loop);
    } else if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS) {
        g_main_loop_quit(loop);
    }
    return TRUE;
}

static void mostrar_fps(GstElement *tela, gdouble fps, gdouble perdidos, gdouble fps_medio, gpointer dados) {
    g_print("fps atual: %.1f | media: %.1f | descartados/s: %.1f\n", fps, fps_medio, perdidos);
}

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    const char *porta = argc > 1 ? argv[1] : "5000";

    gchar *descricao = g_strdup_printf(
        "udpsrc port=%s caps=\"video/mpegts,systemstream=true,packetsize=188\" ! "
        "queue ! tsdemux ! h264parse ! avdec_h264 ! videoconvert ! "
        "fpsdisplaysink name=tela text-overlay=true sync=false signal-fps-measurements=true",
        porta);

    GError *erro = NULL;
    GstElement *pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (!pipeline) {
        g_printerr("Erro ao criar pipeline: %s\n", erro->message);
        g_error_free(erro);
        return 1;
    }

    GstElement *tela = gst_bin_get_by_name(GST_BIN(pipeline), "tela");
    g_signal_connect(tela, "fps-measurements", G_CALLBACK(mostrar_fps), NULL);
    gst_object_unref(tela);

    loop = g_main_loop_new(NULL, FALSE);
    GstBus *bus = gst_element_get_bus(pipeline);
    gst_bus_add_watch(bus, bus_call, NULL);
    gst_object_unref(bus);
    g_unix_signal_add(SIGINT, ao_interromper, NULL);
    g_unix_signal_add(SIGTERM, ao_interromper, NULL);

    g_print("Recebendo na porta %s (Ctrl+C para parar)\n", porta);
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_main_loop_run(loop);

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    g_main_loop_unref(loop);
    return 0;
}
