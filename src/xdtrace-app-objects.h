/* GPL-3.0-or-later. R2007 application object archive policy, no execution. */
static int
xdtrace_application_object (const Dwg_Object *o)
{
  if (!o || !o->parent || o->parent->header.version != R_2007
      || o->supertype != DWG_SUPERTYPE_OBJECT
      || o->fixedtype != DWG_TYPE_UNKNOWN_OBJ || !o->dxfname
      || !o->unknown_bits || !o->num_unknown_bits
      || o->num_unknown_bits > 8 * 1024 * 1024
      || o->bitsize > o->size * 8 || o->num_unknown_bits > o->size * 8)
    return 0;
  /* User-selected omission of this non-graphical Tianzheng configuration only.
     It is archived with an ignored receipt, never presented as interpreted. */
  if (!strcmp (o->dxfname, "TCH_DBCONFIG"))
    return 2;
  if (!strcmp (o->dxfname, "VLO-VL"))
    {
      Bit_Chain d = { 0 };
      BITCODE_BL signature, length, flags;
      size_t payload_bits, i;
      if (o->has_strings || o->num_unknown_bits <= o->size * 8 - o->bitsize + 1)
        return 0;
      payload_bits = o->num_unknown_bits - (o->size * 8 - o->bitsize) - 1;
      d.chain = (unsigned char *)o->unknown_bits;
      d.size = (o->num_unknown_bits + 7) / 8;
      signature = bit_read_BL (&d);
      length = bit_read_BL (&d);
      flags = bit_read_BL (&d);
      if (signature != (BITCODE_BL)-64512 || flags != 0
          || length > 1024 * 1024
          || bit_position (&d) + (size_t)length * 8 != payload_bits)
        return 0;
      for (i = 0; i < length; i++)
        {
          unsigned char c = bit_read_RC (&d);
          if (c < 32 || c > 126)
            return 0;
        }
      return 1;
    }
  return 0;
}
