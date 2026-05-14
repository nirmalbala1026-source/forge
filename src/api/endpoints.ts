import { apiFetch } from './client';
import type {
  HealthStatus,
  PurchaseResult,
  TrendSignal,
  SegmentProfile,
  ProductIdea,
  IngestResponse,
} from './types';

// Health check
export async function getHealth(): Promise<HealthStatus> {
  return apiFetch<HealthStatus>('/api/v1/health');
}

// Predict purchase probability
export async function predictPurchase(
  features: number[]
): Promise<PurchaseResult> {
  return apiFetch<PurchaseResult>('/api/v1/predict/purchase', {
    method: 'POST',
    body: JSON.stringify({ consumer_features: features }),
  });
}

// Get trends (optionally filtered by region)
export async function getTrends(
  region?: string,
  top: number = 10
): Promise<TrendSignal[]> {
  const params = new URLSearchParams();
  if (region) params.append('region', region);
  params.append('top', top.toString());

  return apiFetch<TrendSignal[]>(`/api/v1/trends?${params.toString()}`);
}

// Get all segments
export async function getSegments(): Promise<SegmentProfile[]> {
  return apiFetch<SegmentProfile[]>('/api/v1/segments');
}

// Get recommendations (optionally filtered by segment)
export async function getRecommendations(
  segmentId?: string
): Promise<ProductIdea[]> {
  const params = new URLSearchParams();
  if (segmentId) params.append('segment_id', segmentId);

  const query = params.toString();
  return apiFetch<ProductIdea[]>(
    `/api/v1/recommendations${query ? `?${query}` : ''}`
  );
}

// Ingest sales data (CSV format)
export async function ingestSales(csvData: string): Promise<IngestResponse> {
  return apiFetch<IngestResponse>('/api/v1/ingest/sales', {
    method: 'POST',
    body: JSON.stringify({ csv_data: csvData }),
  });
}
