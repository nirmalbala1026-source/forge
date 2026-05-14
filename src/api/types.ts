// API Types matching C++ backend JSON output

export interface TrendSignal {
  keyword: string;
  growth_rate: number;
  spike_detected: boolean;
  affected_states: string[];
  first_detected_date: string;
  confidence_score: number;
  trend_type: 'local' | 'regional' | 'national_emerging';
  last_updated: string;
}

export interface SegmentProfile {
  segment_id: string;
  segment_name: string;
  size_estimate: number;
  avg_income: number;
  top_states: string[];
  category_affinities: Record<string, number>;
  price_sensitivity: 'low' | 'medium' | 'high';
  seasonal_preference?: string;
}

export interface ProductIdea {
  idea_id: string;
  target_segment_id: string;
  suggested_category: string;
  key_ingredient_trend: string;
  price_tier: 'economy' | 'mid' | 'premium';
  suggested_mrp_range: {
    min: number;
    max: number;
  };
  target_states: string[];
  rationale_text: string;
  score: number;
  trend_growth_score: number;
  segment_size_score: number;
  gap_magnitude_score: number;
  margin_estimate_score: number;
  created_timestamp: string;
  trend_source: string;
  human_readable_summary?: string;
}

export interface PurchaseResult {
  probability: number;
  segment_id: string;
  error?: string;
}

export interface HealthStatus {
  status: string;
  uptime_seconds: number;
  version?: string;
}

export interface ApiError {
  status: number;
  message: string;
}

export interface IngestResponse {
  rows_processed: number;
  errors: number;
  message: string;
}
